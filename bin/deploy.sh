#!/usr/bin/env bash
set -euo pipefail

if [ "$#" -lt 1 ] || [ "$#" -gt 2 ]; then
  printf 'Usage: %s [NAMESPACE] VERSION_OR_IMAGE\n' "$0" >&2
  exit 2
fi
namespace=moosehead
if [ "$#" -eq 2 ]; then
  namespace=$1
  shift
fi
image=$1
if [[ "$image" != */* ]]; then
  image="ghcr.io/danielmunro/moosehead:$image"
fi
version=${image##*:}
if [[ "$version" =~ ^[[:xdigit:]]{40}$ ]]; then
  version=${version:0:7}
fi
timeout=${MHS_HANDOFF_TIMEOUT:-300}
if [[ ! "$timeout" =~ ^[1-9][0-9]*$ ]]; then
  printf 'MHS_HANDOFF_TIMEOUT must be a positive number of seconds.\n' >&2
  exit 2
fi
proxy() { kubectl -n "$namespace" exec deployment/moosehead-proxy -- python /app/proxy.py "$@"; }
proxy_shell() { kubectl -n "$namespace" exec deployment/moosehead-proxy -- sh -c "$1"; }

if ! proxy_shell 'mkdir /data/handoff/deploy.lock' >/dev/null 2>&1; then
  printf 'Another deployment is running or a previous deployment left a lock.\n' >&2
  exit 1
fi
trap 'proxy_shell "rmdir /data/handoff/deploy.lock" >/dev/null 2>&1 || true' EXIT

status=$(proxy status)
if [ "$status" = running ]; then
  # A game without handoff support cannot be replaced without losing sessions.
  if ! kubectl -n "$namespace" exec deployment/moosehead -c mud -- printenv MHS_HANDOFF_DIR >/dev/null; then
    printf 'The running game is not configured for handoff. Install the proxy and perform the one-time bootstrap deploy first.\n' >&2
    exit 1
  fi
  proxy pause
  proxy_shell 'rm -f /data/handoff/sessions /data/handoff/failed && touch /data/handoff/request'
elif [ "$status" != paused ]; then
  printf 'Unexpected proxy status: %s\n' "$status" >&2
  exit 1
fi

# A successful manifest is published only after every connected player saves.
ready=false
for ((attempt=0; attempt<timeout; attempt++)); do
  if proxy_shell 'test -f /data/handoff/sessions' >/dev/null 2>&1; then
    ready=true
    break
  fi
  if proxy_shell 'test -f /data/handoff/failed' >/dev/null 2>&1; then
    proxy cancel
    printf 'The game could not save every player; deployment cancelled.\n' >&2
    exit 1
  fi
  sleep 1
done
if [ "$ready" != true ]; then
  printf 'Handoff has not completed. The proxy remains paused; inspect the game before retrying.\n' >&2
  exit 1
fi

patch=$(MOOSEHEAD_IMAGE="$image" MOOSEHEAD_VERSION="$version" python3 -c '
import datetime, json, os
print(json.dumps({"spec": {"template": {"metadata": {"annotations": {"moosehead.mud/handoff": datetime.datetime.now(datetime.timezone.utc).isoformat()}}, "spec": {"containers": [{"name": "mud", "image": os.environ["MOOSEHEAD_IMAGE"], "env": [{"name": "BUILD_VERSION", "value": os.environ["MOOSEHEAD_VERSION"]}]}]}}}}))
')
kubectl -n "$namespace" patch deployment moosehead --type strategic --patch "$patch"
kubectl -n "$namespace" scale deployment moosehead --replicas=1
kubectl -n "$namespace" rollout status deployment/moosehead --timeout=300s
proxy resume
printf 'Deployed %s to namespace %s.\n' "$image" "$namespace"

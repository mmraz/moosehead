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
repo_dir=$(cd -- "$(dirname -- "$0")/.." && pwd)
if [[ "$version" =~ ^[[:xdigit:]]{40}$ ]]; then
  version=${version:0:7}
fi
if [[ "$version" =~ ^[[:xdigit:]]{7}$ ]]; then
  version=$(printf '%s' "$version" | tr '[:upper:]' '[:lower:]')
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
note_file=
cleanup() {
  if [ -n "$note_file" ]; then
    rm -f "$note_file"
  fi
  proxy_shell "rmdir /data/handoff/deploy.lock" >/dev/null 2>&1 || true
}
trap cleanup EXIT
if ! note_file=$(mktemp "${TMPDIR:-/tmp}/mhs-deployment-note.XXXXXX"); then
  printf 'Warning: could not create a change-note staging file; deployment will continue without a note.\n' >&2
  note_file=
fi

# Record the last successful version on the shared volume. This remains stable
# across a failed rollout, when the deployment spec may already name a new image.
if proxy_shell 'test -f /data/handoff/deployment-note' >/dev/null 2>&1; then
  printf 'A deployment note is still pending; wait for the game to import it before deploying again.\n' >&2
  exit 1
fi
if [[ "$version" =~ ^[[:xdigit:]]{7}$ ]]; then
  previous=$(proxy_shell 'cat /data/handoff/deployed-version' 2>/dev/null || true)
  if [ -z "$previous" ]; then
    previous=$(kubectl -n "$namespace" exec deployment/moosehead -c mud -- printenv BUILD_VERSION 2>/dev/null || true)
    if [[ "$previous" =~ ^[[:xdigit:]]{7}$ || "$previous" =~ ^[[:xdigit:]]{40}$ ]]; then
      if ! printf '%s\n' "$previous" | kubectl -n "$namespace" exec -i deployment/moosehead-proxy -- sh -c \
        'umask 077; cat > /data/handoff/deployed-version.tmp && mv /data/handoff/deployed-version.tmp /data/handoff/deployed-version'; then
        printf 'Warning: could not initialize the change-note baseline; deployment will continue without a note.\n' >&2
        previous=
        rm -f "$note_file"
        note_file=
      fi
    fi
  fi
  if [ -z "$note_file" ]; then
    : # Keep the previous baseline until a later deployment can prepare a note.
  elif [[ "$previous" =~ ^[[:xdigit:]]{7}$ || "$previous" =~ ^[[:xdigit:]]{40}$ ]]; then
    if ! python3 "$repo_dir/bin/deployment-changes.py" "$previous" "$version" > "$note_file"; then
      printf 'Warning: change note could not be prepared; the previous version will remain recorded.\n' >&2
      rm -f "$note_file"
      note_file=
    fi
  else
    printf 'Previous image version is unavailable; this deployment will establish the change-note baseline.\n' >&2
  fi
fi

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
if [[ "$version" =~ ^[[:xdigit:]]{7}$ ]]; then
  if [ -n "$note_file" ] && [ -s "$note_file" ]; then
    supported=$(proxy_shell 'cat /data/handoff/deployment-notes-supported' 2>/dev/null || true)
    if [ "$supported" != "$version" ]; then
      printf 'Warning: this image does not advertise deployment-note support; no change note was staged.\n' >&2
      : > "$note_file"
    fi
  fi
  if [ -z "$note_file" ]; then
    : # Keep the previous baseline so a later deployment can include these changes.
  elif [ -s "$note_file" ]; then
    if ! kubectl -n "$namespace" exec -i deployment/moosehead-proxy -- sh -c \
      'umask 077; IFS= read -r version || exit 1; stamp=$(date +%s) || exit 1; case "$stamp" in *[!0-9]*|"") exit 1;; esac; { printf "%s %s\n" "$version" "$stamp" && cat; } > /data/handoff/deployment-note.tmp && mv /data/handoff/deployment-note.tmp /data/handoff/deployment-note' < "$note_file"; then
      printf 'Warning: could not stage the deployment change note; the previous version remains recorded.\n' >&2
    elif ! printf '%s\n' "$version" | kubectl -n "$namespace" exec -i deployment/moosehead-proxy -- sh -c \
      'umask 077; cat > /data/handoff/deployed-version.tmp && mv /data/handoff/deployed-version.tmp /data/handoff/deployed-version'; then
      printf 'Warning: could not record the deployed version; later notes may repeat changes.\n' >&2
    fi
  elif ! printf '%s\n' "$version" | kubectl -n "$namespace" exec -i deployment/moosehead-proxy -- sh -c \
    'umask 077; cat > /data/handoff/deployed-version.tmp && mv /data/handoff/deployed-version.tmp /data/handoff/deployed-version'; then
    printf 'Warning: could not record the deployed version.\n' >&2
  fi
elif [[ "$version" =~ ^v[a-zA-Z0-9_.-]*$ ]]; then
  # Track the deployed release separately until release-based notes are wired up.
  # Keep the old SHA note baseline so the transition does not discard history.
  if ! printf '%s\n' "$version" | kubectl -n "$namespace" exec -i deployment/moosehead-proxy -- sh -c \
    'umask 077; cat > /data/handoff/deployed-release.tmp && mv /data/handoff/deployed-release.tmp /data/handoff/deployed-release'; then
    printf 'Warning: could not record the deployed release.\n' >&2
  fi
  printf 'Release change notes are not available yet; the previous note baseline is retained.\n' >&2
else
  # An arbitrary image has no reliable Git ancestry for the next deployment.
  printf 'Non-release image: no deployment change note will be generated.\n' >&2
  if ! proxy_shell 'rm -f /data/handoff/deployed-version'; then
    printf 'Warning: could not clear the previous change-note baseline.\n' >&2
  fi
fi
proxy resume
printf 'Deployed %s to namespace %s.\n' "$image" "$namespace"

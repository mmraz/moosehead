#!/usr/bin/env bash
set -euo pipefail

if [ "$#" -lt 1 ] || [ "$#" -gt 2 ]; then
  printf 'Usage: %s [NAMESPACE] HANDOFF_IMAGE\n' "$0" >&2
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
if [[ "$version" =~ ^[[:xdigit:]]{40}$ ]]; then version=${version:0:7}; fi
repo_dir=$(cd -- "$(dirname -- "$0")/.." && pwd)

printf 'Installing the proxy requires one game restart; ask connected players to save and log out first.\n'
kubectl -n "$namespace" create configmap moosehead-proxy --from-file="proxy.py=$repo_dir/proxy/proxy.py" --dry-run=client -o yaml | kubectl -n "$namespace" apply -f -
kubectl -n "$namespace" apply -f "$repo_dir/deploy/proxy.yaml"
kubectl -n "$namespace" rollout restart deployment/moosehead-proxy
kubectl -n "$namespace" rollout status deployment/moosehead-proxy --timeout=300s
patch=$(MOOSEHEAD_IMAGE="$image" MOOSEHEAD_VERSION="$version" python3 -c '
import json, os
print(json.dumps({"spec": {"template": {"spec": {"containers": [{"name": "mud", "image": os.environ["MOOSEHEAD_IMAGE"], "env": [{"name": "MHS_HANDOFF_DIR", "value": "/mud/moosehead/data/handoff"}, {"name": "BUILD_VERSION", "value": os.environ["MOOSEHEAD_VERSION"]}]}]}}}}))
')
kubectl -n "$namespace" patch deployment moosehead --type strategic --patch "$patch"
kubectl -n "$namespace" scale deployment moosehead --replicas=1
kubectl -n "$namespace" rollout status deployment/moosehead --timeout=300s
kubectl -n "$namespace" patch service moosehead-game --type merge --patch '{"spec":{"selector":{"app":"moosehead-proxy"}}}'
printf 'Proxy installed. Future deployments can use bin/deploy.sh.\n'

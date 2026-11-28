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
patch=$(MOOSEHEAD_IMAGE="$image" MOOSEHEAD_VERSION="$version" python3 -c '
import json, os
print(json.dumps({"spec": {"template": {"spec": {"containers": [{"name": "mud", "image": os.environ["MOOSEHEAD_IMAGE"], "env": [{"name": "BUILD_VERSION", "value": os.environ["MOOSEHEAD_VERSION"]}]}]}}}}))
')
kubectl -n "$namespace" patch deployment moosehead --type strategic --patch "$patch"
kubectl -n "$namespace" scale deployment moosehead --replicas=1
kubectl -n "$namespace" rollout status deployment/moosehead --timeout=300s
printf 'Deployed %s to namespace %s.\n' "$image" "$namespace"

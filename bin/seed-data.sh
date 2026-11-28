#!/usr/bin/env bash
set -euo pipefail

if [ "$#" -lt 1 ] || [ "$#" -gt 2 ]; then
  printf 'Usage: %s [NAMESPACE] /path/to/restored-data\n' "$0" >&2
  exit 2
fi
namespace=moosehead
if [ "$#" -eq 2 ]; then
  namespace=$1
  shift
fi
source_dir=$1
script_dir=$(cd -- "$(dirname -- "$0")" && pwd)
for entry in area/area.act area/new_helps.are player; do
  if [ ! -e "$source_dir/$entry" ]; then
    printf 'Missing required backup path: %s\n' "$source_dir/$entry" >&2
    exit 1
  fi
done
kubectl -n "$namespace" get pvc moosehead-data >/dev/null
if [ "$(kubectl -n "$namespace" get deployment moosehead -o jsonpath='{.spec.replicas}')" != 0 ]; then
  printf 'Scale the Moosehead deployment to zero before seeding.\n' >&2
  exit 1
fi
if [ -n "$(kubectl -n "$namespace" get pods -l app=moosehead -o name)" ]; then
  printf 'Wait for all Moosehead pods to stop before seeding.\n' >&2
  exit 1
fi
if [ -n "$(kubectl -n "$namespace" get pod moosehead-data-seed --ignore-not-found -o name)" ]; then
  printf 'A seed pod already exists; resolve it before continuing.\n' >&2
  exit 1
fi
kubectl -n "$namespace" apply -f "$script_dir/../deploy/seed-pod.yaml"
trap 'kubectl -n "$namespace" delete pod moosehead-data-seed --ignore-not-found --wait=true' EXIT
kubectl -n "$namespace" wait --for=condition=Ready pod/moosehead-data-seed --timeout=180s
if ! kubectl -n "$namespace" exec moosehead-data-seed -- sh -c 'test -z "$(find /data -mindepth 1 ! -name lost+found -print -quit)"'; then
  printf 'The volume is not empty; refusing to overwrite existing data.\n' >&2
  exit 1
fi
COPYFILE_DISABLE=1 tar --exclude='._*' -C "$source_dir" -cf - . | kubectl -n "$namespace" exec -i moosehead-data-seed -- tar -xf - -C /data
kubectl -n "$namespace" exec moosehead-data-seed -- sh -c 'test -f /data/area/area.act && test -f /data/area/new_helps.are && test -d /data/player && mkdir -p /data/gods /data/clan /data/clanbak /data/collated /data/newareas'
printf 'Seeded Moosehead data in namespace %s.\n' "$namespace"

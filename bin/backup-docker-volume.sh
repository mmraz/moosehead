#!/usr/bin/env bash
set -euo pipefail

if [ "$#" -ne 1 ]; then
  printf 'Usage: %s ENV_FILE\n' "$0" >&2
  exit 2
fi
docker run --volume mud-data:/backup/data --env-file "$1" --rm \
  --entrypoint backup offen/docker-volume-backup:v2

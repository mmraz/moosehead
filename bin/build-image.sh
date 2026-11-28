#!/usr/bin/env bash
set -euo pipefail

if [ "$#" -ne 1 ]; then
  printf 'Usage: %s IMAGE[:TAG]\n' "$0" >&2
  exit 2
fi
repo_dir=$(cd -- "$(dirname -- "$0")/.." && pwd)
docker build -t "$1" "$repo_dir"

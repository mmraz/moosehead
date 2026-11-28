#!/usr/bin/env bash
set -euo pipefail

repo_dir=$(cd -- "$(dirname -- "$0")/.." && pwd)
docker build --build-arg RUN_VERSION=GAME_VERSION -f "$repo_dir/Dockerfile-test" -t mhs:test "$repo_dir"
docker run --rm mhs:test

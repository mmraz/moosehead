#!/usr/bin/env bash
set -euo pipefail

run_version=GAME_VERSION
tail_logs=false
for arg in "$@"; do
  case "$arg" in
    -o|--olc) run_version=OLC_VERSION ;;
    -t|--tail) tail_logs=true ;;
    *) printf 'Usage: %s [--olc] [--tail]\n' "$0" >&2; exit 2 ;;
  esac
done

repo_dir=$(cd -- "$(dirname -- "$0")/.." && pwd)
version=$(git -C "$repo_dir" rev-parse --short=7 HEAD)
docker build --build-arg "RUN_VERSION=$run_version" -t mhs:latest "$repo_dir"
container=$(docker ps --quiet --filter label=mhs)
if [ -n "$container" ]; then
  # Docker accepts multiple container IDs from this filter.
  while IFS= read -r id; do
    docker stop "$id"
    docker rm "$id"
  done <<< "$container"
fi
container=$(docker run --publish 4000:4000 --publish 4080:4080 \
  --mount type=volume,src=mud-data,dst=/mud/moosehead/data \
  --restart unless-stopped --detach --label mhs=true --tty \
  mhs:latest "$version" 4000 4080)
printf 'Started container %s\n' "$container"
if "$tail_logs"; then
  docker logs -f "$container"
fi

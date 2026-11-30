#!/usr/bin/env bash
set -euo pipefail

repo_dir=$(cd -- "$(dirname -- "$0")/.." && pwd)
formatter=${CLANG_FORMAT:-clang-format}
expected_version=$(cat "$repo_dir/.clang-format-version")
actual_version=$("$formatter" --version | awk '{print $NF}')
if [[ "$actual_version" != "$expected_version" ]]; then
  printf 'Expected clang-format %s, got %s.\n' "$expected_version" "$actual_version" >&2
  exit 1
fi
cd "$repo_dir"
git ls-files -z --cached --others --exclude-standard -- 'src/*.c' 'src/*.h' 'test/*.c' 'test/*.h' |
  while IFS= read -r -d '' source_file; do
    if [[ -f $source_file ]]; then
      printf '%s\0' "$source_file"
    fi
  done |
  xargs -0 "$formatter" --dry-run --Werror

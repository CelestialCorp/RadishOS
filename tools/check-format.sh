#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT_DIR"

git diff --check
if git grep -nI -E '[[:blank:]]+$' -- \
    '*.c' '*.h' '*.S' '*.mk' '*.sh' '*.py' '*.yml' Makefile config.mk; then
    echo "Formatting check: trailing whitespace found" >&2
    exit 1
fi

echo "Formatting check: PASS (tracked source whitespace)"

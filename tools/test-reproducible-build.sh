#!/usr/bin/env bash
set -euo pipefail
ROOT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT_DIR"
CLANG_BIN="${CLANG:-clang-23}"
LLD_BIN="${LLD:-ld.lld-23}"
READELF_BIN="${READELF:-readelf}"
export LC_ALL=C TZ=UTC
export SOURCE_DATE_EPOCH="${SOURCE_DATE_EPOCH:-0}"
mkdir -p build
rm -rf build/t2-a build/t2-b
echo "T2 source commit: $(git rev-parse HEAD 2>/dev/null || echo unknown)"
echo "T2 environment: $(uname -a)"
echo "T2 SOURCE_DATE_EPOCH=$SOURCE_DATE_EPOCH"
echo "T2 build A: make BUILD_DIR=build/t2-a"
make --no-print-directory CLANG="$CLANG_BIN" LLD="$LLD_BIN" READELF="$READELF_BIN" BUILD_DIR=build/t2-a all verify
echo "T2 build B: make BUILD_DIR=build/t2-b"
make --no-print-directory CLANG="$CLANG_BIN" LLD="$LLD_BIN" READELF="$READELF_BIN" BUILD_DIR=build/t2-b all verify
hash_a="$(sha256sum build/t2-a/kernel.elf | awk '{print $1}')"
hash_b="$(sha256sum build/t2-b/kernel.elf | awk '{print $1}')"
echo "T2 SHA256 A: $hash_a"
echo "T2 SHA256 B: $hash_b"
[[ "$hash_a" == "$hash_b" ]] || { echo "T2 reproducibility: FAIL" >&2; exit 1; }
cmp --silent build/t2-a/kernel.elf build/t2-b/kernel.elf
echo "T2 reproducibility: PASS"

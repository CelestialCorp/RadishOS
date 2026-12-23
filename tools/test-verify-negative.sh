#!/usr/bin/env bash
set -euo pipefail
export LC_ALL=C
export LANG=C

ROOT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT_DIR"

CLANG_BIN="${CLANG:-clang-23}"
LLD_BIN="${LLD:-ld.lld-23}"
READELF_BIN="${READELF:-readelf}"
TMP_DIR="$(mktemp -d)"
trap 'rm -rf "$TMP_DIR"' EXIT

sed 's/^ENTRY(_start)$/ENTRY(kernel_main)/' boot/linker/kernel.ld > "$TMP_DIR/kernel-negative.ld"
grep -q '^ENTRY(kernel_main)$' "$TMP_DIR/kernel-negative.ld"

NEGATIVE_CANARY_LDFLAGS="-nostdlib -static -z max-page-size=0x1000 -T $TMP_DIR/kernel-negative.ld"
echo "T1 negative control: deliberately link with kernel_main as ELF entry"
make --no-print-directory CLANG="$CLANG_BIN" LLD="$LLD_BIN" READELF="$READELF_BIN" CANARY_LDFLAGS="$NEGATIVE_CANARY_LDFLAGS" BUILD_DIR="$TMP_DIR/build" all

if make --no-print-directory CLANG="$CLANG_BIN" LLD="$LLD_BIN" READELF="$READELF_BIN" CANARY_LDFLAGS="$NEGATIVE_CANARY_LDFLAGS" BUILD_DIR="$TMP_DIR/build" verify; then
  echo "T1 negative control: FAIL (invalid entry point was accepted)" >&2
  exit 1
fi

echo "T1 negative control: PASS (invalid entry point rejected)"

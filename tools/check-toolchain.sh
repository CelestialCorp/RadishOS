#!/usr/bin/env bash
set -euo pipefail
ROOT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
VERSIONS_FILE="$ROOT_DIR/toolchain/versions.mk"
EXPECTED_VERSION="$(sed -n 's/^LLVM_VERSION := //p' "$VERSIONS_FILE")"
STATUS="$(sed -n 's/^TOOLCHAIN_STATUS := //p' "$VERSIONS_FILE")"
if [[ -z "$EXPECTED_VERSION" || -z "$STATUS" ]]; then
  echo "ERROR: cannot read candidate toolchain version" >&2
  exit 2
fi
CLANG_BIN="${CLANG:-clang-23}"
LLD_BIN="${LLD:-ld.lld-23}"
READELF_BIN="${READELF:-readelf}"
for tool in "$CLANG_BIN" "$LLD_BIN" "$READELF_BIN"; do
  command -v "$tool" >/dev/null 2>&1 || { echo "ERROR: tool not found: $tool" >&2; exit 127; }
done
clang_output="$("$CLANG_BIN" --version)"
lld_output="$("$LLD_BIN" --version)"
readelf_output="$("$READELF_BIN" --version | head -n 1)"
grep -Fq "clang version $EXPECTED_VERSION" <<<"$clang_output" || { echo "ERROR: expected Clang $EXPECTED_VERSION; got $(head -n 1 <<<"$clang_output")" >&2; exit 1; }
grep -Fq "LLD $EXPECTED_VERSION" <<<"$lld_output" || { echo "ERROR: expected LLD $EXPECTED_VERSION; got $(head -n 1 <<<"$lld_output")" >&2; exit 1; }
echo "Toolchain candidate status: $STATUS"
echo "Expected LLVM version: $EXPECTED_VERSION"
echo "Clang: $(head -n 1 <<<"$clang_output")"
echo "LLD: $(head -n 1 <<<"$lld_output")"
echo "readelf: $readelf_output"
echo "Toolchain version check: PASS"

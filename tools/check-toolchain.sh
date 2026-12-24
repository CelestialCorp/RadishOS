#!/usr/bin/env bash
set -euo pipefail
ROOT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
VERSIONS_FILE="$ROOT_DIR/toolchain/versions.mk"
EXPECTED_VERSION="$(sed -n 's/^LLVM_VERSION := //p' "$VERSIONS_FILE")"
STATUS="$(sed -n 's/^TOOLCHAIN_STATUS := //p' "$VERSIONS_FILE")"
DEV_VERSION="$(sed -n 's/^DEBIAN_13_LLVM_VERSION := //p' "$VERSIONS_FILE")"
if [[ -z "$EXPECTED_VERSION" || -z "$STATUS" ]]; then
  echo "ERROR: cannot read pinned toolchain version" >&2
  exit 2
fi

# RADISHOS_TOOLCHAIN_MODE selects the acceptance set:
#   official (default, required for releases/CI): only the pinned LLVM_VERSION.
#   dev: the pinned version plus the Debian 13 development version from versions.mk.
MODE="${RADISHOS_TOOLCHAIN_MODE:-official}"
if [[ "$MODE" == "official" ]]; then
  SUPPORTED_VERSIONS=("$EXPECTED_VERSION")
elif [[ "$MODE" == "dev" ]]; then
  if [[ -z "$DEV_VERSION" ]]; then
    echo "ERROR: DEBIAN_13_LLVM_VERSION missing from $VERSIONS_FILE" >&2
    exit 2
  fi
  SUPPORTED_VERSIONS=("$EXPECTED_VERSION" "$DEV_VERSION")
else
  echo "ERROR: unknown RADISHOS_TOOLCHAIN_MODE: $MODE (expected official or dev)" >&2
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

clang_version_line="$(head -n 1 <<<"$clang_output")"
lld_version_line="$(head -n 1 <<<"$lld_output")"
clang_version="$(sed -nE 's/.*clang version ([0-9]+\.[0-9]+\.[0-9]+).*/\1/p' <<<"$clang_version_line")"
lld_version="$(sed -nE 's/.*LLD ([0-9]+\.[0-9]+\.[0-9]+).*/\1/p' <<<"$lld_version_line")"

version_ok=0
for v in "${SUPPORTED_VERSIONS[@]}"; do
  if [[ "$clang_version" == "$v" && "$lld_version" == "$v" ]]; then
    version_ok=1
    break
  fi
done

if [[ $version_ok -eq 0 ]]; then
  echo "ERROR: unsupported toolchain version (mode: $MODE)" >&2
  echo "Expected one of: ${SUPPORTED_VERSIONS[*]}" >&2
  echo "Clang: $clang_version_line" >&2
  echo "LLD: $lld_version_line" >&2
  exit 1
fi

echo "Toolchain mode: $MODE"
echo "Toolchain pin status: $STATUS"
echo "Official LLVM version: $EXPECTED_VERSION"
echo "Clang: $clang_version_line"
echo "LLD: $lld_version_line"
echo "readelf: $readelf_output"
echo "Toolchain version check: PASS"

#!/usr/bin/env bash
set -euo pipefail
export LC_ALL=C
export LANG=C

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
CLANG_BIN="${CLANG:-clang-23}"
LLD_BIN="${LLD:-ld.lld-23}"
READELF_BIN="${READELF:-readelf}"
OBJDUMP_BIN="${OBJDUMP:-objdump}"
BUILD_DIR="${BUILD_DIR:-$ROOT_DIR/build}"
FIXTURE_DIR="$BUILD_DIR/verify-elf-negative"
VERIFY="$ROOT_DIR/tools/verify-boot-elf.sh"

mkdir -p "$FIXTURE_DIR"
trap 'rm -rf "$FIXTURE_DIR"' EXIT

cat > "$FIXTURE_DIR/simd.S" <<'ASM'
.section .text
.global _start
.type _start,@function
_start:
    ret
.global simd_probe
.type simd_probe,@function
simd_probe:
    movaps %xmm0, %xmm1
    ret
ASM

cat > "$FIXTURE_DIR/x87.S" <<'ASM'
.section .text
.global _start
.type _start,@function
_start:
    fninit
    fld1
    ret
ASM

cat > "$FIXTURE_DIR/plain.S" <<'ASM'
.section .text
.global _start
.type _start,@function
_start:
    ret
ASM

printf 'not an ELF file\\n' > "$FIXTURE_DIR/invalid.elf"
if READELF="$READELF_BIN" OBJDUMP="$OBJDUMP_BIN" BUILD_DIR="$FIXTURE_DIR" bash "$VERIFY" "$FIXTURE_DIR/invalid.elf" >/dev/null 2>&1; then
    echo "Negative ELF test failed: malformed ELF was accepted" >&2
    exit 1
fi
echo "Negative ELF test: malformed file rejected"

"$CLANG_BIN" --target=x86_64-unknown-none-elf -c "$FIXTURE_DIR/simd.S" -o "$FIXTURE_DIR/simd.o"
"$LLD_BIN" -nostdlib -static -e _start -o "$FIXTURE_DIR/simd.elf" "$FIXTURE_DIR/simd.o"

if READELF="$READELF_BIN" OBJDUMP="$OBJDUMP_BIN" BUILD_DIR="$FIXTURE_DIR" bash "$VERIFY" "$FIXTURE_DIR/simd.elf" >/dev/null 2>&1; then
    echo "Negative ELF test failed: SIMD instruction was accepted" >&2
    exit 1
fi
echo "Negative ELF test: SIMD instruction rejected"

"$CLANG_BIN" --target=x86_64-unknown-none-elf -c "$FIXTURE_DIR/x87.S" -o "$FIXTURE_DIR/x87.o"
"$LLD_BIN" -nostdlib -static -e _start -o "$FIXTURE_DIR/x87.elf" "$FIXTURE_DIR/x87.o"

if READELF="$READELF_BIN" OBJDUMP="$OBJDUMP_BIN" BUILD_DIR="$FIXTURE_DIR" bash "$VERIFY" "$FIXTURE_DIR/x87.elf" >/dev/null 2>&1; then
    echo "Negative ELF test failed: x87 instruction was accepted" >&2
    exit 1
fi
echo "Negative ELF test: x87 instruction rejected"

"$CLANG_BIN" --target=x86_64-unknown-none-elf -c "$FIXTURE_DIR/plain.S" -o "$FIXTURE_DIR/plain.o"
"$LLD_BIN" -pie -dynamic-linker /lib64/ld-linux-x86-64.so.2 -e _start \
    -o "$FIXTURE_DIR/interp.elf" "$FIXTURE_DIR/plain.o"

if ! "$READELF_BIN" -lW "$FIXTURE_DIR/interp.elf" | grep 'INTERP' >/dev/null; then
    echo "Negative ELF test setup failed: fixture has no PT_INTERP" >&2
    exit 1
fi

if READELF="$READELF_BIN" OBJDUMP="$OBJDUMP_BIN" BUILD_DIR="$FIXTURE_DIR" bash "$VERIFY" "$FIXTURE_DIR/interp.elf" >/dev/null 2>&1; then
    echo "Negative ELF test failed: PT_INTERP was accepted" >&2
    exit 1
fi
echo "Negative ELF test: PT_INTERP rejected"

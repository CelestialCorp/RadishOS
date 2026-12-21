#!/usr/bin/env bash
set -euo pipefail

READELF_BIN="${READELF:-readelf}"
BUILD_DIR="${BUILD_DIR:-build}"
ELF="${1:-$BUILD_DIR/kernel-test.elf}"

test -f "$ELF"
"$READELF_BIN" -h "$ELF" | grep -Eq 'Class:[[:space:]]+ELF64'
"$READELF_BIN" -h "$ELF" | grep -Eq 'Machine:[[:space:]]+Advanced Micro Devices X86-64'
! "$READELF_BIN" -l "$ELF" | grep -q INTERP
"$READELF_BIN" -SW "$ELF" | grep -Eq '[[:space:]]\.limine_requests[[:space:]]'
"$READELF_BIN" -Ws "$ELF" | awk '$8 == "_start" && $4 == "FUNC" && $5 == "GLOBAL" { print "0x" $2; found = 1 } END { if (!found) exit 1 }' > "$BUILD_DIR/boot-entry-symbol.txt"
"$READELF_BIN" -h "$ELF" | awk '/Entry point address:/ { print $4 }' > "$BUILD_DIR/boot-entry-header.txt"
symbol_addr="$(cat "$BUILD_DIR/boot-entry-symbol.txt")"
header_addr="$(cat "$BUILD_DIR/boot-entry-header.txt")"
test "$((symbol_addr))" -eq "$((header_addr))"
grep -Eq '^0xffffffff8[0-9a-fA-F]{7}$' <<<"$header_addr"

"$READELF_BIN" -lW "$ELF" | awk '
    $1 == "LOAD" {
        flags = ""
        for (i = 7; i <= NF; i++) flags = flags $i
        if (flags ~ /W/ && flags ~ /E/) bad = 1
    }
    END { exit bad }
'

echo "Limine ELF verification: PASS"

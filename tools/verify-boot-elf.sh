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

for symbol in limine_base_revision limine_bootloader_info_request limine_hhdm_request limine_paging_mode_request limine_memmap_request limine_framebuffer_request; do
    "$READELF_BIN" -Ws "$ELF" | awk -v wanted="$symbol" '$8 == wanted && $5 == "GLOBAL" { found = 1 } END { exit !found }' || {
        echo "Missing Limine request symbol: $symbol" >&2
        exit 1
    }
done

echo "Limine ELF verification: PASS"

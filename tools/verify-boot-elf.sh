#!/usr/bin/env bash
set -Eeuo pipefail
export LC_ALL=C
export LANG=C

trap 'rc=$?; printf "ELF verification failed: file=%s line=%s status=%s command=%s\\n" "$ELF" "$LINENO" "$rc" "$BASH_COMMAND" >&2; exit "$rc"' ERR

# Prefer llvm-readelf matching the Clang version for consistent ELF parsing.
# If READELF is explicitly set, use it. Otherwise, try to infer from CLANG.
EXPLICIT_READELF="${READELF:-}"
if [[ -n "$EXPLICIT_READELF" ]]; then
    READELF_BIN="${READELF}"
elif [[ "${CLANG:-}" == *"-19" ]]; then
    READELF_BIN="llvm-readelf-19"
elif [[ "${CLANG:-}" == *"-23" ]]; then
    READELF_BIN="llvm-readelf-23"
else
    READELF_BIN="readelf"
fi

if ! command -v "$READELF_BIN" >/dev/null 2>&1; then
    if [[ -n "$EXPLICIT_READELF" ]]; then
        echo "ELF verification failed: requested readelf tool not found: $READELF_BIN" >&2
        exit 127
    fi
    READELF_BIN="readelf"
fi

OBJDUMP_BIN="${OBJDUMP:-objdump}"
BUILD_DIR="${BUILD_DIR:-build}"
ELF="${1:-$BUILD_DIR/kernel-test.elf}"

test -f "$ELF"
echo "ELF reader: $READELF_BIN"
echo "Verifying Limine ELF: $ELF"

# A freestanding kernel must not depend on a userspace dynamic interpreter.
if "$READELF_BIN" -lW "$ELF" | grep 'INTERP' >/dev/null; then
    echo "Invalid kernel ELF: PT_INTERP is not permitted ($ELF)" >&2
    exit 1
fi

# M4 owns baseline FXSAVE/FXRSTOR state after CPUID validation. Permit only
# the small initialization/save/restore/MXCSR instruction set used by that
# contract. Continue rejecting x87 arithmetic, MMX, SIMD registers, AVX and
# extended-state management.
if "$OBJDUMP_BIN" -d --no-show-raw-insn "$ELF" | awk '
    /^[[:space:]]*[[:xdigit:]]+:/ {
        line = $0
        sub(/^[^:]*:[[:space:]]*/, "", line)
        split(line, fields, /[[:space:]]+/)
        mnemonic = fields[1]
        operands = line
        allowed_m4 = (mnemonic == "fninit" || mnemonic == "fxsave64" ||
                      mnemonic == "fxrstor64" || mnemonic == "ldmxcsr" ||
                      mnemonic == "stmxcsr")
        if (operands ~ /%?(xmm|ymm|zmm)[0-9]+/ ||
            operands ~ /%?mm[0-7]/ ||
            (mnemonic ~ /^f/ && !allowed_m4) ||
            mnemonic ~ /^(xsave|xrstor|xgetbv|xsetbv|emms|femms|vzeroupper|vzeroall|clts)/) {
            print "Forbidden FPU/SIMD instruction: " $0 > "/dev/stderr"
            bad = 1
        }
    }
    END { exit bad }
'; then
    :
else
    echo "Invalid kernel ELF: FPU/SIMD instructions detected ($ELF)" >&2
    exit 1
fi

"$READELF_BIN" -h "$ELF" | grep -E 'Class:[[:space:]]+ELF64' >/dev/null
"$READELF_BIN" -h "$ELF" | grep -E 'Machine:[[:space:]]+Advanced Micro Devices X86-64' >/dev/null
"$READELF_BIN" -SW "$ELF" | grep -E '[[:space:]]\.limine_requests[[:space:]]' >/dev/null
"$READELF_BIN" -Ws "$ELF" | awk '$8 == "_start" && $4 == "FUNC" && $5 == "GLOBAL" { print "0x" $2; found = 1 } END { if (!found) exit 1 }' > "$BUILD_DIR/boot-entry-symbol.txt"
"$READELF_BIN" -h "$ELF" | awk '/Entry point address:/ { print $4 }' > "$BUILD_DIR/boot-entry-header.txt"
symbol_addr="$(cat "$BUILD_DIR/boot-entry-symbol.txt")"
header_addr="$(cat "$BUILD_DIR/boot-entry-header.txt")"
test "$((symbol_addr))" -eq "$((header_addr))"
# -i: llvm-readelf prints uppercase hex (0xFFFFFFFF...), GNU readelf lowercase.
grep -Eqi '^0xffffffff8[0-9a-f]{7}$' <<<"$header_addr"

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

echo "Limine ELF verification: PASS ($ELF)"

#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
QEMU_BIN="${QEMU:-qemu-system-x86_64}"
TIMEOUT_BIN="${TIMEOUT:-timeout}"
QEMU_CPU="${QEMU_CPU:-qemu64}"
BUILD_DIR="$ROOT_DIR/build"

run_case() {
    local name="$1"
    local iso="$2"
    local expected_status="$3"
    local expected_marker="$4"
    local log="$BUILD_DIR/qemu-$name.log"
    local status=0

    rm -f "$log"
    set +e
    "$TIMEOUT_BIN" --foreground 30s "$QEMU_BIN" \
        -machine q35 -cpu "$QEMU_CPU" -cpu "$QEMU_CPU" -m 256M -boot order=d -cdrom "$iso" \
        -display none -monitor none -serial "file:$log" \
        -no-reboot -no-shutdown \
        -device isa-debug-exit,iobase=0xf4,iosize=0x04
    status=$?
    set -e

    if [[ "$status" -ne "$expected_status" ]]; then
        echo "QEMU $name: expected exit $expected_status, got $status" >&2
        python3 "$ROOT_DIR/tools/test/decode-qemu-exit.py" "$status" || true
        [[ -f "$log" ]] && cat "$log" >&2
        return 1
    fi

    if ! python3 "$ROOT_DIR/tools/test/serial-check.py" --log "$log" --expect "$expected_marker"; then
        echo "QEMU $name: expected marker not found: $expected_marker" >&2
        [[ -f "$log" ]] && cat "$log" >&2
        return 1
    fi

    echo "QEMU $name: PASS (exit $status, marker $expected_marker)"
}

command -v "$QEMU_BIN" >/dev/null
command -v "$TIMEOUT_BIN" >/dev/null
test -f "$BUILD_DIR/radishos-test.iso"
test -f "$BUILD_DIR/radishos-negative.iso"

# isa-debug-exit returns (value << 1) | 1: 0x10 -> 33, 0x11 -> 35.
run_case positive "$BUILD_DIR/radishos-test.iso" 33 "RADISHOS:BOOT:PASS"
run_case negative "$BUILD_DIR/radishos-negative.iso" 35 "RADISHOS:BOOT:FAIL:INJECTED"

# Exercise the UEFI path separately from the BIOS path. Ubuntu's ovmf package
# provides the firmware image; fail closed if the expected firmware is absent.
# Ubuntu's OVMF package uses versioned firmware filenames on some releases
# (for example OVMF_CODE_4M.fd). Prefer an explicit override, then known paths,
# then a bounded discovery under the standard firmware directories.
if [[ -z "${OVMF_CODE:-}" ]]; then
    for candidate in \
        /usr/share/OVMF/OVMF_CODE.fd \
        /usr/share/OVMF/OVMF_CODE_4M.fd \
        /usr/share/edk2/ovmf/OVMF_CODE.fd \
        /usr/share/edk2/ovmf/OVMF_CODE_4M.fd; do
        if [[ -f "$candidate" ]]; then
            OVMF_CODE="$candidate"
            break
        fi
    done
fi
if [[ -z "${OVMF_CODE:-}" ]]; then
    OVMF_CODE="$(find /usr/share/OVMF /usr/share/edk2/ovmf \
        -maxdepth 2 -type f -name 'OVMF_CODE*.fd' -print -quit 2>/dev/null || true)"
fi
if [[ -z "${OVMF_CODE:-}" || ! -f "$OVMF_CODE" ]]; then
    echo "QEMU UEFI: OVMF firmware image not found; set OVMF_CODE to a readable OVMF_CODE*.fd file" >&2
    exit 1
fi
echo "QEMU UEFI: using firmware $OVMF_CODE"
echo "QEMU CPU model: $QEMU_CPU"

run_uefi_case() {
    local log="$BUILD_DIR/qemu-uefi-positive.log"
    local status=0
    rm -f "$log"
    set +e
    "$TIMEOUT_BIN" --foreground 30s "$QEMU_BIN" \
        -machine q35 -m 256M -boot order=d -cdrom "$BUILD_DIR/radishos-test.iso" \
        -bios "$OVMF_CODE" -display none -monitor none -serial "file:$log" \
        -no-reboot -no-shutdown \
        -device isa-debug-exit,iobase=0xf4,iosize=0x04
    status=$?
    set -e
    if [[ "$status" -ne 33 ]]; then
        echo "QEMU UEFI: expected exit 33, got $status" >&2
        python3 "$ROOT_DIR/tools/test/decode-qemu-exit.py" "$status" || true
        [[ -f "$log" ]] && cat "$log" >&2
        return 1
    fi
    if ! python3 "$ROOT_DIR/tools/test/serial-check.py" --log "$log" --expect "RADISHOS:BOOT:PASS"; then
        echo "QEMU UEFI: positive boot marker not found" >&2
        [[ -f "$log" ]] && cat "$log" >&2
        return 1
    fi
    echo "QEMU UEFI: PASS (exit $status, positive boot marker)"
}

run_uefi_case

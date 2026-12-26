#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
# No -no-shutdown on isa-debug-exit runs: QEMU 10 routes the device exit through
# the shutdown-request path, which -no-shutdown swallows (exit code never reaches host).
QEMU_BIN="${QEMU:-qemu-system-x86_64}"
TIMEOUT_BIN="${TIMEOUT:-timeout}"
QEMU_CPU="${QEMU_CPU:-qemu64}"
BUILD_DIR="$ROOT_DIR/build"

run_fatal_exception_case() {
    local iso="$1" log="$BUILD_DIR/qemu-exception-negative.log" status=0
    rm -f "$log"
    set +e
    "$TIMEOUT_BIN" --foreground 120s "$QEMU_BIN" \
        -machine q35 -cpu "$QEMU_CPU" -m 256M -boot order=d -cdrom "$iso" \
        -display none -monitor none -serial "file:$log" -no-reboot -no-shutdown
    status=$?
    set -e
    if [[ "$status" -ne 124 ]]; then
        echo "QEMU unexpected-UD2: expected panic/halt timeout 124, got $status" >&2
        [[ -f "$log" ]] && cat "$log" >&2
        return 1
    fi
    python3 "$ROOT_DIR/tools/test/serial-check.py" --log "$log" --expect "RADISHOS:M2:EXCEPTION:FATAL"
    echo "QEMU unexpected-UD2: PASS (unarmed exception remained fatal)"
}

run_fatal_page_fault_case() {
    local iso="$1" log="$BUILD_DIR/qemu-page-fault-negative.log" status=0
    rm -f "$log"
    set +e
    "$TIMEOUT_BIN" --foreground 120s "$QEMU_BIN" \
        -machine q35 -cpu "$QEMU_CPU" -m 256M -boot order=d -cdrom "$iso" \
        -display none -monitor none -serial "file:$log" -no-reboot -no-shutdown
    status=$?
    set -e
    if [[ "$status" -ne 124 ]]; then
        echo "QEMU unexpected-page-fault: expected panic/halt timeout 124, got $status" >&2
        [[ -f "$log" ]] && cat "$log" >&2
        return 1
    fi
    python3 "$ROOT_DIR/tools/test/serial-check.py" --log "$log" --expect "RADISHOS:M3:PAGE_FAULT:FATAL"
    echo "QEMU unexpected-page-fault: PASS (unhandled page fault entered panic)"
}

run_case() {
    local name="$1" iso="$2" expected_status="$3" expected_marker="$4"
    local extra="${5:-}"
    local log="$BUILD_DIR/qemu-$name.log" status=0
    rm -f "$log"
    set +e
    "$TIMEOUT_BIN" --foreground 120s "$QEMU_BIN" \
        -machine q35 -cpu "$QEMU_CPU" -m 256M -boot order=d -cdrom "$iso" \
        -display none -monitor none -serial "file:$log" \
        -no-reboot \
        -device isa-debug-exit,iobase=0xf4,iosize=0x04 $extra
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
test -f "$BUILD_DIR/radishos-exception-negative.iso"
test -f "$BUILD_DIR/radishos-page-fault-negative.iso"
# --- M5f VirtIO Block pattern disk ---
python3 "$ROOT_DIR/tools/gen-virtio-image.py" "$BUILD_DIR/virtio-pattern.img"
VIRTIO_EXTRA="-drive file=$BUILD_DIR/virtio-pattern.img,format=raw,if=none,id=virtio0 -device virtio-blk-pci,drive=virtio0,disable-legacy=on"

run_case positive "$BUILD_DIR/radishos-test.iso" 33 "RADISHOS:BOOT:PASS" "$VIRTIO_EXTRA"
python3 "$ROOT_DIR/tools/test/serial-check.py" --log "$BUILD_DIR/qemu-positive.log" --expect "RADISHOS:M2:CPU:PASS"
python3 "$ROOT_DIR/tools/test/serial-check.py" --log "$BUILD_DIR/qemu-positive.log" --expect "RADISHOS:M2:TABLES:PASS"
python3 "$ROOT_DIR/tools/test/serial-check.py" --log "$BUILD_DIR/qemu-positive.log" --expect "RADISHOS:M2:T5:PASS"
python3 "$ROOT_DIR/tools/test/serial-check.py" --log "$BUILD_DIR/qemu-positive.log" --expect "RADISHOS:M2:UD2:PASS"
python3 "$ROOT_DIR/tools/test/serial-check.py" --log "$BUILD_DIR/qemu-positive.log" --expect "RADISHOS:M2:TIMER:PASS"
python3 "$ROOT_DIR/tools/test/serial-check.py" --log "$BUILD_DIR/qemu-positive.log" --expect "RADISHOS:M3:PMM:PASS"
python3 "$ROOT_DIR/tools/test/serial-check.py" --log "$BUILD_DIR/qemu-positive.log" --expect "RADISHOS:M3:HHDM:PASS"
python3 "$ROOT_DIR/tools/test/serial-check.py" --log "$BUILD_DIR/qemu-positive.log" --expect "RADISHOS:M3:PAGING:PASS"
python3 "$ROOT_DIR/tools/test/serial-check.py" --log "$BUILD_DIR/qemu-positive.log" --expect "RADISHOS:M3:VMM:PASS"
python3 "$ROOT_DIR/tools/test/serial-check.py" --log "$BUILD_DIR/qemu-positive.log" --expect "RADISHOS:M3:ADDRESS_SPACE:PASS"
python3 "$ROOT_DIR/tools/test/serial-check.py" --log "$BUILD_DIR/qemu-positive.log" --expect "RADISHOS:M3:HEAP:PASS"
for marker in "RADISHOS:M4:INIT:PASS" "RADISHOS:M4:FPU:PASS" "RADISHOS:M4:PER_CPU:PASS" "RADISHOS:M4:SCHEDULER:PASS" "RADISHOS:M4:SYNC:PASS" "RADISHOS:M4:TASK:PASS" "RADISHOS:M4:SLAB:PASS" "RADISHOS:M4:PCI:PASS"; do
    python3 "$ROOT_DIR/tools/test/serial-check.py" --log "$BUILD_DIR/qemu-positive.log" --expect "$marker"
done
for marker in "RADISHOS:M5:SYSCALL:READY" "RADISHOS:M5:PAGING:PASS" "RADISHOS:M5:GDT:PASS" "RADISHOS:M5:SYSRET:PASS" "RADISHOS:M5:CAP:PASS" "RADISHOS:M5:USERMODE:PASS" "RADISHOS:M5:SYSCALL:PASS" "RADISHOS:M5:UACCESS:PASS" "RADISHOS:M5:IPC:PASS" "RADISHOS:M5:DERIVE:PASS" "RADISHOS:M5:REVOKE:PASS" "RADISHOS:M5:ISOLATION:PASS" "RADISHOS:M5:FAULT:PASS" "RADISHOS:M5:PROTECTION:PASS" "RADISHOS:M5:IPC_QUEUE:PASS" "RADISHOS:M5:IPC_XPROC:PASS" "RADISHOS:M6:IPC_QUEUE_UNIT:PASS" "RADISHOS:M6:IPC_IDENTITY:PASS" "RADISHOS:M6:IPC_ROLLBACK:PASS" "RADISHOS:M6:IPC_COPY_FAILURE:PASS" "RADISHOS:M6:IPC_CAP_PID:PASS" "RADISHOS:M6:IPC_HANDLE_ROLLBACK:PASS" "RADISHOS:M5:REVOKE_UNIT:PASS" "RADISHOS:M5:CAP_XPROC:PASS" "RADISHOS:M5:REVOKE_XPROC:PASS" "RADISHOS:M5:CAP_TYPES:PASS" "RADISHOS:M5:ELF_REJECT:PASS" "RADISHOS:M5:ABORT_CLEANUP:PASS" "RADISHOS:M5:INITRD_PARSE:PASS" "RADISHOS:M5:INITRD:PASS" "RADISHOS:M6:PROCESS_LIFECYCLE:PASS" "RADISHOS:M5:INIT:PASS" "RADISHOS:M5:DMA:PASS" "RADISHOS:M5:VIRTIO:VALIDATION:PASS" "RADISHOS:M5:VIRTIO:READ1:PASS" "RADISHOS:M5:VIRTIO:READ2:PASS" "RADISHOS:M5:VIRTIO:ERROR:PASS" "RADISHOS:M5:VIRTIO:PASS"; do
    python3 "$ROOT_DIR/tools/test/serial-check.py" --log "$BUILD_DIR/qemu-positive.log" --expect "$marker"
done
run_case positive-nodrive "$BUILD_DIR/radishos-test.iso" 33 "RADISHOS:M5:VIRTIO:ABSENT"
python3 "$ROOT_DIR/tools/test/serial-check.py" --log "$BUILD_DIR/qemu-positive-nodrive.log" --reject "RADISHOS:M5:VIRTIO:PASS"
python3 "$ROOT_DIR/tools/test/serial-check.py" --log "$BUILD_DIR/qemu-positive-nodrive.log" --expect "RADISHOS:M5:DMA:PASS"
run_case negative "$BUILD_DIR/radishos-negative.iso" 35 "RADISHOS:BOOT:FAIL:INJECTED"
run_fatal_exception_case "$BUILD_DIR/radishos-exception-negative.iso"
run_fatal_page_fault_case "$BUILD_DIR/radishos-page-fault-negative.iso"

if [[ -z "${OVMF_CODE:-}" && -z "${OVMF_VARS:-}" ]]; then
    for firmware_dir in /usr/share/OVMF /usr/share/edk2/ovmf; do
        if [[ -f "$firmware_dir/OVMF_CODE_4M.fd" && -f "$firmware_dir/OVMF_VARS_4M.fd" ]]; then
            OVMF_CODE="$firmware_dir/OVMF_CODE_4M.fd"
            OVMF_VARS="$firmware_dir/OVMF_VARS_4M.fd"
            break
        fi
    done
fi
if [[ -z "${OVMF_CODE:-}" || ! -f "$OVMF_CODE" || -z "${OVMF_VARS:-}" || ! -f "$OVMF_VARS" ]]; then
    echo "QEMU UEFI: matching OVMF_CODE_4M.fd and OVMF_VARS_4M.fd are required" >&2
    exit 1
fi
OVMF_VARS_COPY="$BUILD_DIR/OVMF_VARS.fd"
cp "$OVMF_VARS" "$OVMF_VARS_COPY"
echo "QEMU UEFI: CODE=$OVMF_CODE VARS=$OVMF_VARS"
echo "QEMU CPU model: $QEMU_CPU"

log="$BUILD_DIR/qemu-uefi-positive.log"
status=0
rm -f "$log"
set +e
"$TIMEOUT_BIN" --foreground 120s "$QEMU_BIN" \
    -machine q35 -cpu "$QEMU_CPU" -m 256M -boot order=d -cdrom "$BUILD_DIR/radishos-test.iso" \
    -drive if=pflash,format=raw,unit=0,file="$OVMF_CODE",readonly=on \
    -drive if=pflash,format=raw,unit=1,file="$OVMF_VARS_COPY" \
    -display none -monitor none -serial "file:$log" -no-reboot \
    -device isa-debug-exit,iobase=0xf4,iosize=0x04
status=$?
set -e
if [[ "$status" -ne 33 ]]; then
    echo "QEMU UEFI: expected exit 33, got $status" >&2
    python3 "$ROOT_DIR/tools/test/decode-qemu-exit.py" "$status" || true
    [[ -f "$log" ]] && cat "$log" >&2
    exit 1
fi
python3 "$ROOT_DIR/tools/test/serial-check.py" --log "$log" --expect "RADISHOS:BOOT:PASS"
python3 "$ROOT_DIR/tools/test/serial-check.py" --log "$log" --expect "RADISHOS:M2:CPU:PASS"
python3 "$ROOT_DIR/tools/test/serial-check.py" --log "$log" --expect "RADISHOS:M2:TABLES:PASS"
python3 "$ROOT_DIR/tools/test/serial-check.py" --log "$log" --expect "RADISHOS:M2:T5:PASS"
python3 "$ROOT_DIR/tools/test/serial-check.py" --log "$log" --expect "RADISHOS:M2:UD2:PASS"
python3 "$ROOT_DIR/tools/test/serial-check.py" --log "$log" --expect "RADISHOS:M2:TIMER:PASS"
python3 "$ROOT_DIR/tools/test/serial-check.py" --log "$log" --expect "RADISHOS:M3:PMM:PASS"
python3 "$ROOT_DIR/tools/test/serial-check.py" --log "$log" --expect "RADISHOS:M3:HHDM:PASS"
python3 "$ROOT_DIR/tools/test/serial-check.py" --log "$log" --expect "RADISHOS:M3:PAGING:PASS"
python3 "$ROOT_DIR/tools/test/serial-check.py" --log "$log" --expect "RADISHOS:M3:VMM:PASS"
python3 "$ROOT_DIR/tools/test/serial-check.py" --log "$log" --expect "RADISHOS:M3:ADDRESS_SPACE:PASS"
python3 "$ROOT_DIR/tools/test/serial-check.py" --log "$log" --expect "RADISHOS:M3:HEAP:PASS"
for marker in "RADISHOS:M4:INIT:PASS" "RADISHOS:M4:SCHEDULER:PASS" "RADISHOS:M4:SYNC:PASS" "RADISHOS:M4:SLAB:PASS" "RADISHOS:M4:PCI:PASS"; do
    python3 "$ROOT_DIR/tools/test/serial-check.py" --log "$log" --expect "$marker"
done
# UEFI runs the same M5 user-mode, IPC, capability and initrd suite.
# No VirtIO drive is attached to this firmware case, so ABSENT is the
# expected device result while DMA ownership tests still run.
for marker in \
    "RADISHOS:M5:SYSCALL:READY" "RADISHOS:M5:PAGING:PASS" \
    "RADISHOS:M5:GDT:PASS" "RADISHOS:M5:SYSRET:PASS" \
    "RADISHOS:M5:CAP:PASS" "RADISHOS:M5:CAP_TYPES:PASS" \
    "RADISHOS:M5:ELF_REJECT:PASS" "RADISHOS:M5:ABORT_CLEANUP:PASS" \
    "RADISHOS:M5:USERMODE:PASS" "RADISHOS:M5:SYSCALL:PASS" \
    "RADISHOS:M5:UACCESS:PASS" "RADISHOS:M5:IPC:PASS" \
    "RADISHOS:M5:DERIVE:PASS" "RADISHOS:M5:REVOKE:PASS" \
    "RADISHOS:M5:ISOLATION:PASS" "RADISHOS:M5:FAULT:PASS" \
    "RADISHOS:M5:PROTECTION:PASS" "RADISHOS:M5:IPC_QUEUE:PASS" \
    "RADISHOS:M5:IPC_XPROC:PASS" "RADISHOS:M5:REVOKE_UNIT:PASS" \
    "RADISHOS:M6:IPC_QUEUE_UNIT:PASS" "RADISHOS:M6:IPC_IDENTITY:PASS" \
    "RADISHOS:M6:IPC_ROLLBACK:PASS" "RADISHOS:M6:IPC_CAP_PID:PASS" \
    "RADISHOS:M6:IPC_COPY_FAILURE:PASS" \
    "RADISHOS:M6:IPC_HANDLE_ROLLBACK:PASS" \
    "RADISHOS:M5:CAP_XPROC:PASS" "RADISHOS:M5:REVOKE_XPROC:PASS" \
    "RADISHOS:M5:INITRD_PARSE:PASS" "RADISHOS:M5:INITRD:PASS" \
    "RADISHOS:M6:PROCESS_LIFECYCLE:PASS" \
    "RADISHOS:M5:INIT:PASS" "RADISHOS:M5:DMA:PASS" \
    "RADISHOS:M5:VIRTIO:ABSENT"; do
    python3 "$ROOT_DIR/tools/test/serial-check.py" --log "$log" --expect "$marker"
done
echo "QEMU UEFI: PASS (M5 userland/initrd suite, VirtIO absent as expected)"

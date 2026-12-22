#!/usr/bin/env bash
set -euo pipefail
ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
QEMU_BIN="${QEMU:-qemu-system-x86_64}"
cd "$ROOT_DIR"
mkdir -p build
log="$ROOT_DIR/build/qemu-debug-smoke.log"
rm -f "$log"
bash tools/debug.sh >"$log" 2>&1 &
qemu_pid=$!
cleanup() {
    kill "$qemu_pid" 2>/dev/null || true
    wait "$qemu_pid" 2>/dev/null || true
}
trap cleanup EXIT
connected=false
for _ in $(seq 1 50); do
    if (exec 3<>/dev/tcp/127.0.0.1/1234) 2>/dev/null; then
        connected=true
        break
    fi
    if ! kill -0 "$qemu_pid" 2>/dev/null; then
        cat "$log" >&2
        echo "QEMU debug target exited before opening GDB port" >&2
        exit 1
    fi
    sleep 0.1
done
if [[ "$connected" != true ]]; then
    cat "$log" >&2
    echo "QEMU GDB remote stub did not listen on 127.0.0.1:1234" >&2
    exit 1
fi
echo "QEMU GDB remote stub: PASS"

#!/usr/bin/env bash
set -euo pipefail
ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
QEMU_BIN="${QEMU:-qemu-system-x86_64}"
cd "$ROOT_DIR"
make boot-image
exec "$QEMU_BIN" -machine q35 -cpu qemu64 -m 256M \
    -cdrom build/radishos.iso -display none -monitor none \
    -serial stdio -no-reboot -S -gdb tcp:127.0.0.1:1234 "$@"

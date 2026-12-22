#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT_DIR"

make check-toolchain
make check-format
make all verify
make boot-kernel verify-boot verify-boot-negative
make test-libk reproducible
make boot-image
make qemu-test

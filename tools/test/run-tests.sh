#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
cd "$ROOT_DIR"

make check-toolchain check-format
make all verify verify-negative
make boot-kernel verify-boot verify-boot-negative
make test-libk reproducible
make qemu-test

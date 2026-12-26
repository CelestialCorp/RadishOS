#!/usr/bin/env python3
"""Deterministic pattern disk for the M5f VirtIO Block QEMU test.

Byte at sector `s`, offset `j` equals (s + j) & 0xff — the same
formula the kernel test uses to verify reads. The image is a fixed
512 sectors (256 KiB) so capacity and out-of-range behaviour are
reproducible across runs.
"""

import argparse
import pathlib

SECTORS = 512
SECTOR_SIZE = 512


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("output", type=pathlib.Path)
    args = parser.parse_args()
    data = bytearray(SECTORS * SECTOR_SIZE)
    for sector in range(SECTORS):
        base = sector * SECTOR_SIZE
        for offset in range(SECTOR_SIZE):
            data[base + offset] = (sector + offset) & 0xFF
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_bytes(data)
    print(f"gen-virtio-image: wrote {args.output} ({len(data)} bytes)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

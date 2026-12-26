#!/usr/bin/env python3
"""Decode the host exit status produced by QEMU isa-debug-exit."""

import argparse
import sys


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("status", type=int, help="QEMU process exit status")
    args = parser.parse_args()

    if args.status < 0 or args.status > 255 or args.status % 2 == 0:
        print(
            "decode-qemu-exit: status is not a valid isa-debug-exit result",
            file=sys.stderr,
        )
        return 2

    guest_value = (args.status - 1) // 2
    print(f"host_status={args.status} guest_value=0x{guest_value:02x} ({guest_value})")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

#!/usr/bin/env python3
"""Check that a QEMU serial log contains all required markers."""

import argparse
from pathlib import Path
import sys


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--log", required=True, type=Path)
    parser.add_argument("--expect", action="append", default=[])
    parser.add_argument("--reject", action="append", default=[])
    args = parser.parse_args()

    try:
        content = args.log.read_text(encoding="utf-8", errors="replace")
    except OSError as error:
        print(f"serial-check: cannot read {args.log}: {error}", file=sys.stderr)
        return 2

    missing = [marker for marker in args.expect if marker not in content]
    present = [marker for marker in args.reject if marker in content]
    if missing or present:
        for marker in missing:
            print(f"serial-check: missing marker: {marker}", file=sys.stderr)
        for marker in present:
            print(f"serial-check: forbidden marker found: {marker}", file=sys.stderr)
        return 1

    print(f"serial-check: PASS ({args.log})")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

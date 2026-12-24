#!/usr/bin/env python3
"""Deterministic uSTAR initrd generator (ADR 0009).

Produces a byte-reproducible POSIX uSTAR archive: fixed mtime, uid,
gid, uname/gname, mode, sorted entry order, no PAX/GNU extensions.
The strict kernel/host parser (kernel/initrd/ustar.c) validates the
output; tools/test_initrd_fs checks round-trip and every corruption
class.

Usage: mkinitrd.py OUTPUT.tar NAME=PATH ...
  NAME is the archive-internal path (e.g. boot/init), PATH the host
  file to store under it.
"""
import argparse
import os
import tarfile


def add_file(archive, arcname, host_path, mode=0o644):
    with open(host_path, "rb") as handle:
        data = handle.read()
    info = tarfile.TarInfo(name=arcname)
    info.type = tarfile.REGTYPE
    info.mode = mode
    info.uid = 0
    info.gid = 0
    info.uname = ""
    info.gname = ""
    info.mtime = 0
    info.size = len(data)
    archive.addfile(info, fileobj=__import__("io").BytesIO(data))


def add_dir(archive, arcname, mode=0o755):
    info = tarfile.TarInfo(name=arcname)
    info.type = tarfile.DIRTYPE
    info.mode = mode
    info.uid = 0
    info.gid = 0
    info.uname = ""
    info.gname = ""
    info.mtime = 0
    info.size = 0
    archive.addfile(info)


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("output")
    parser.add_argument("entries", nargs="+", metavar="NAME=PATH")
    args = parser.parse_args()

    pairs = []
    for entry in args.entries:
        if "=" not in entry:
            print(f"mkinitrd: bad entry {entry!r}, want NAME=PATH", flush=True)
            return 2
        name, path = entry.split("=", 1)
        if not name or name.startswith("/") or ".." in name.split("/"):
            print(f"mkinitrd: invalid archive name {name!r}", flush=True)
            return 2
        if not os.path.isfile(path):
            print(f"mkinitrd: missing file {path}", flush=True)
            return 2
        pairs.append((name, path))

    # Deterministic order: parent directories first, then entries by
    # archive path.
    directories = set()
    for name, _ in pairs:
        parts = name.split("/")
        for i in range(1, len(parts)):
            directories.add("/".join(parts[:i]))

    os.makedirs(os.path.dirname(os.path.abspath(args.output)) or ".",
                exist_ok=True)
    with tarfile.open(args.output, "w", format=tarfile.USTAR_FORMAT) as archive:
        for directory in sorted(directories):
            add_dir(archive, directory)
        for name, path in sorted(pairs):
            add_file(archive, name, path)

    print(f"mkinitrd: wrote {args.output} ({os.path.getsize(args.output)} bytes)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

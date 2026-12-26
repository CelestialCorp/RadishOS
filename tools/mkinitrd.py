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


MAX_INITRD_SIZE = 64 * 1024 * 1024
MAX_USTAR_NAME_BYTES = 100
TAR_BLOCK_SIZE = 512
TAR_RECORD_SIZE = 10240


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
    file_names = set()
    output_real = os.path.realpath(args.output)
    estimated_size = 2 * TAR_BLOCK_SIZE
    for entry in args.entries:
        if "=" not in entry:
            print(f"mkinitrd: bad entry {entry!r}, want NAME=PATH", flush=True)
            return 2
        name, path = entry.split("=", 1)
        parts = name.split("/")
        try:
            encoded_name = name.encode("utf-8")
        except UnicodeEncodeError:
            print(f"mkinitrd: invalid archive name {name!r}", flush=True)
            return 2
        if (not name or name.startswith("/") or name.endswith("/") or
                len(encoded_name) > MAX_USTAR_NAME_BYTES or
                any(part in ("", ".", "..") for part in parts) or
                any(ord(char) < 0x20 or ord(char) == 0x7f for char in name)):
            print(f"mkinitrd: invalid archive name {name!r}", flush=True)
            return 2
        if name in file_names:
            print(f"mkinitrd: duplicate archive name {name!r}", flush=True)
            return 2
        if not os.path.isfile(path):
            print(f"mkinitrd: missing file {path}", flush=True)
            return 2
        same_file = os.path.exists(args.output) and os.path.samefile(args.output, path)
        if os.path.realpath(path) == output_real or same_file:
            print("mkinitrd: output must not overwrite an input file", flush=True)
            return 2
        size = os.path.getsize(path)
        if size > MAX_INITRD_SIZE:
            print(f"mkinitrd: input too large {path}", flush=True)
            return 2
        estimated_size += TAR_BLOCK_SIZE + ((size + TAR_BLOCK_SIZE - 1) // TAR_BLOCK_SIZE) * TAR_BLOCK_SIZE
        file_names.add(name)
        pairs.append((name, path))

    # Deterministic order: parent directories first, then entries by
    # archive path. A file cannot also be a parent directory.
    directories = set()
    for name, _ in pairs:
        parts = name.split("/")
        for i in range(1, len(parts)):
            directories.add("/".join(parts[:i]))
    if directories & file_names:
        print("mkinitrd: a file path conflicts with a directory path", flush=True)
        return 2
    estimated_size += len(directories) * TAR_BLOCK_SIZE
    estimated_size = ((estimated_size + TAR_RECORD_SIZE - 1) // TAR_RECORD_SIZE) * TAR_RECORD_SIZE
    if estimated_size > MAX_INITRD_SIZE:
        print("mkinitrd: archive exceeds the 64 MiB kernel limit", flush=True)
        return 2

    os.makedirs(os.path.dirname(os.path.abspath(args.output)) or ".",
                exist_ok=True)
    with tarfile.open(args.output, "w", format=tarfile.USTAR_FORMAT) as archive:
        for directory in sorted(directories):
            add_dir(archive, directory)
        for name, path in sorted(pairs):
            add_file(archive, name, path)

    actual_size = os.path.getsize(args.output)
    if actual_size > MAX_INITRD_SIZE:
        os.remove(args.output)
        print("mkinitrd: generated archive exceeds the 64 MiB kernel limit", flush=True)
        return 2
    print(f"mkinitrd: wrote {args.output} ({actual_size} bytes)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

#!/usr/bin/env python3
"""Host regression tests for the deterministic uSTAR initrd generator."""
import pathlib
import subprocess
import sys
import tarfile
import tempfile

ROOT = pathlib.Path(__file__).resolve().parents[2]
SCRIPT = ROOT / "tools" / "mkinitrd.py"


def run(output, *entries):
    return subprocess.run(
        [sys.executable, str(SCRIPT), str(output), *entries],
        check=False, capture_output=True, text=True
    )


def reject_case(directory, host, name, suffix):
    output = directory / f"reject-{suffix}.tar"
    result = run(output, f"{name}={host}")
    assert result.returncode == 2, (name, result.stdout, result.stderr)
    assert not output.exists(), name


def main():
    with tempfile.TemporaryDirectory(prefix="radish-mkinitrd-") as temp:
        directory = pathlib.Path(temp)
        host = directory / "payload.bin"
        host.write_bytes(b"RadishOS initrd deterministic test" + bytes([10]))

        first = directory / "first.tar"
        second = directory / "second.tar"
        result = run(first, f"boot/init={host}")
        assert result.returncode == 0, (result.stdout, result.stderr)
        result = run(second, f"boot/init={host}")
        assert result.returncode == 0, (result.stdout, result.stderr)
        assert first.read_bytes() == second.read_bytes(), "archive is not reproducible"
        with tarfile.open(first, "r:") as archive:
            assert archive.getnames() == ["boot", "boot/init"]
            assert archive.extractfile("boot/init").read() == host.read_bytes()

        invalid_names = [
            "../escape", "/absolute", "a//b", "a/./b", "a/../b",
            "trailing/", "bad" + chr(10) + "name", "x" * 101
        ]
        for index, name in enumerate(invalid_names):
            reject_case(directory, host, name, str(index))

        duplicate = directory / "duplicate.tar"
        result = run(duplicate, f"same={host}", f"same={host}")
        assert result.returncode == 2 and not duplicate.exists()

        conflict = directory / "conflict.tar"
        result = run(conflict, f"node={host}", f"node/child={host}")
        assert result.returncode == 2 and not conflict.exists()

        overwrite = run(host, f"payload={host}")
        assert overwrite.returncode == 2, (overwrite.stdout, overwrite.stderr)
        assert host.read_bytes().startswith(b"RadishOS"), "input was overwritten"

        oversized = directory / "oversized.bin"
        with oversized.open("wb") as handle:
            handle.truncate(64 * 1024 * 1024 + 1)
        reject_case(directory, oversized, "boot/oversized", "oversized")

    print("test_mkinitrd: PASS")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
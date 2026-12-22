# Third-Party Components

## Purpose

This file records external tools, code, specifications, and runtime components used to build or operate RadishOS. It is an inventory and policy document, not a blanket approval of every future dependency.

## Current toolchain and host tools

The project has approved the LLVM/Clang + LLD toolchain family. LLVM/Clang/LLD 23.1.8 and the Ubuntu 24.04 apt package versions are recorded as a tested candidate lock in `toolchain/versions.mk`; they remain Proposed pending founder approval. The runner image and host-tool environment are not pinned to an immutable snapshot.

The current canary build also uses GNU Make for build orchestration and GNU `readelf` for ELF inspection. Versions installed on a developer machine are environment facts, not approved project-wide pins.

## Boot protocol and bootloader

Limine is the proposed boot protocol/bootloader for M1. The exact protocol specification commit, base revision, bootloader release, and artifact hashes must be recorded before implementation is treated as reproducible. This proposal is not yet a final founder-approved ADR.

## Project license

Original RadishOS source code and documentation are designated BSD-2-Clause by accepted ADR 0016. This does not change the license of third-party tools, bootloaders, firmware, specifications, or other upstream materials. Record each dependency's own license and notices independently. The root LICENSE file and copyright notice are pending the founder's exact copyright-holder text.

## Dependency admission requirements

Before adding a third-party library, source tree, tool, binary, or generated artifact:
1. identify its upstream project and immutable version or commit;
2. record its license and redistribution obligations;
3. record hashes for downloaded binary artifacts;
4. describe why it is needed and whether a smaller alternative exists;
5. identify build-time and runtime exposure;
6. document patches and how they are maintained;
7. obtain review before vendoring or introducing it into a trusted boot path.

Do not copy code with unknown licensing or provenance. Do not vendor generated binaries without a documented reason and integrity check.

## Inventory status

No third-party source library or bootloader binary is currently declared as vendored by this document. The build depends on host-installed tools listed above. Update this inventory when dependencies are added or pinned.

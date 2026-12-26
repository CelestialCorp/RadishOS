# Third-Party Components

## Purpose

This file records external tools, code, specifications, and runtime components used to build or operate RadishOS. It is an inventory and policy document, not a blanket approval of every future dependency.

## Current toolchain and host tools

The founder approved LLVM/Clang + LLD as the toolchain family. Under the M0 closure authorization, LLVM/Clang/LLD 23.1.8 is the selected version pin. Exact package versions are recorded in `toolchain/versions.mk`. The GitHub-hosted Ubuntu 24.04 runner image and apt repository state are not immutable snapshots; CI records actual installed versions, so bit-for-bit reproducibility across arbitrary future runner images is not claimed.

The current canary build also uses GNU Make for build orchestration and GNU `readelf` for ELF inspection. Versions installed on a developer machine are environment facts, not approved project-wide pins.

## Boot protocol and bootloader

Limine v12.12.0 and protocol base revision 6 are selected for the initial M1 boot path. The normative protocol reference is pinned to commit `877c2d4c50e170575f8b8e7fbf7b8fa89b1dc157`; the bootloader archive hash is recorded in `toolchain/versions.mk`. These choices are limited to the initial x86-64 boot path and do not imply UEFI boot has been verified.

## Project license

Original RadishOS source code and documentation are designated BSD-2-Clause by accepted ADR 0016. This does not change the license of third-party tools, bootloaders, firmware, specifications, or other upstream materials. Record each dependency's own license and notices independently. The root LICENSE file contains the full BSD-2-Clause text and the approved copyright notice `Copyright (c) 2026, CelestialCorp`.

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

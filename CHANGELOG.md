# Changelog

Notable project changes are recorded here. Entries describe repository changes, not claims that a milestone or test gate is complete.

## Unreleased

- M5 audit hardening: capability derivation requires strict rights reduction and object-specific rights; handle/capability updates are serialized against preemption and exhausted handle slots are retired before generation wrap; IPC rejects non-endpoint or revoked transferred handles; ELF PT_LOAD segments cannot share a permission page, W+X and unsupported dynamic images are rejected, and the loader enforces a 64 MiB image bound; DMA descriptors remain stable tombstones; VirtIO PCI capabilities, notify offsets, completion IDs/lengths and timeout ownership are validated; initrd generation rejects unsafe names and archives over 64 MiB; process-map rollback verifies physical-page ownership; QEMU UEFI checks the full M5 marker suite. Added missing M5 ABI, security, trust, driver and bootstrap specifications. Final CI validation is pending.

- M3: avviata l'implementazione del memory management con HHDM, PMM bitmap dinamica, paging/TLB, VMM, address-space lifecycle, page-fault panic, bootstrap heap e test QEMU pianificati. Stato e prove da aggiornare dopo CI; non dichiarare M3 completata prima delle verifiche finali.

- M1: aggiunti test kernel modulari, script di build/run/test, verifica BIOS e UEFI con OVMF; CI push e PR PASS sul commit `3ee032cc3c91d5ab05bbc20a5245db45d3461d3b`. La baseline CPU x86-64-v1 resta Proposed in ADR 0017.

- Closed M0 foundation: accepted initial x86-64/Limine/higher-half contract, pinned LLVM/Clang/LLD 23.1.8, BSD-2-Clause license, formal T1/T2 gates, and green CI evidence.

- Added M0 foundation, boot-contract, device-ownership, testing, and ADR documentation.
- Added a freestanding ELF canary for compiler/linker pipeline verification.
- Strengthened canary ELF verification and documented its current test evidence.
- Added initial contribution, review, security, third-party, and code-of-conduct policies.
- Added the BSD-2-Clause project license with CelestialCorp copyright attribution.
- Pinned the initial LLVM/Clang/LLD version and documented M0 test gates and boot-contract decisions.
- M0 closure evidence and current limitations are tracked in `docs/roadmap/m0-foundation.md`.

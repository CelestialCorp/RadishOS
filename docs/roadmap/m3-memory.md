# M3 — Memory Management

**Status: COMPLETED — 2026-12-22.** The M3 implementation was hardened and regression-tested through code commit `83d935b5de4273939679ee83da59174924d4a6dd`; the original implementation commit is `9afa437dd09a7eb3c4190997ab11794c7739da4e`.

## Scope

- x86-64 four-level paging primitives and TLB invalidation.
- Limine HHDM validation and physical/virtual conversion.
- Physical frame allocator (PMM).
- Current-address-space virtual memory manager (VMM).
- Kernel address-space object lifecycle.
- Fatal page-fault diagnostics.
- Bootstrap kernel heap.
- Kernel tests and BIOS/UEFI regression evidence.

Out of scope: user-mode mappings, demand paging, copy-on-write, swap, slab, process/thread integration, scheduler, DMA/IOMMU isolation, and SMP synchronization.

## Technical contract

The implementation follows accepted ADR 0008 (higher-half ELF) and ADR 0017 (four-level paging; NX optional). PMM uses a bitmap sized from the memory map, with metadata stored in usable RAM and excluded from allocation. It reserves the first MiB and linked kernel physical image. Paging retains Limine's active CR3 and creates supervisor-only 4 KiB mappings; user and global-page flags are rejected. VMM only allocates virtual pages after the end of the HHDM span and before the kernel image base, and only maps PMM-owned frames. HHDM is used for page-table access. Address spaces share the upper half and start with an empty lower half; paging operations through secondary (non-boot) roots may map or unmap only lower-half addresses. This protects shared upper-half kernel mappings and ensures destroy reclaims only software-owned lower-half page-table trees, never leaf data frames. Page faults are fatal in M3. The bootstrap heap allocates contiguous PMM pages through HHDM.

## Files

- [x] docs/spec/memory-model.md
- [x] docs/roadmap/m3-memory.md
- [x] kernel/arch/x86_64/memory/paging.c/.h
- [x] kernel/arch/x86_64/memory/tlb.c/.h
- [x] kernel/arch/x86_64/memory/hhdm.c/.h
- [x] kernel/mm/README.md
- [x] kernel/mm/pmm.c/.h
- [x] kernel/mm/vmm.c/.h
- [x] kernel/mm/address_space.c/.h
- [x] kernel/mm/page_fault.c/.h
- [x] kernel/mm/heap.c/.h
- [x] tests/kernel/test_memory.c

## Verification plan

- PMM: aligned allocation, misaligned-free rejection, contiguous allocation/alignment, free, duplicate-free rejection, allocation ownership, and exact free-page accounting (before/after values match).
- HHDM: physical-to-virtual-to-physical round trip and rejection of non-HHDM kernel virtual addresses.
- Paging/VMM/TLB: 4 KiB map/translate/unmap, actual mapped writes, remapping to a different frame, frame ownership, supervisor-only permissions, global/user rejection, HHDM/reserved-range rejection, and 1 GiB/2 MiB large-page translation.
- Address spaces: create, kernel-half inheritance, empty lower half, forged-root rejection, active-root destroy rejection, rejection of upper-half map/unmap through secondary roots, private lower-half mapping, CR3 switch/restore, and teardown without freeing leaf frames.
- Heap: multi-page allocation, write/read, and release.
- Fault policy: unhandled vector 14 must report CR2 and enter panic.
- CI: pinned Clang/LLD build, existing host tests, QEMU BIOS and UEFI, plus all M1/M2 regressions.

## Exit criteria

- [x] All assigned source and documentation files are integrated.
- [x] PMM, paging, HHDM, TLB, VMM, address-space, page-fault, and heap tests pass.
- [x] Positive BIOS and UEFI boot tests pass.
- [x] Expected negative page-fault test passes.
- [x] Existing M1/M2 positive and negative tests pass.
- [x] CI push and pull-request runs succeed on the same final head commit.
- [x] Artifacts and SHA-256 digests are recorded.
- [x] No known blocking defect remains.

## Final verification evidence

Implementation commit: `9afa437dd09a7eb3c4190997ab11794c7739da4e`

All four required GitHub Actions runs completed successfully on that exact commit:

- Build/BIOS/UEFI push run [51166630227](https://github.com/CelestialCorp/RadishOS/actions/runs/51166630227): SUCCESS.
- Build/BIOS/UEFI pull-request run [51166648618](https://github.com/CelestialCorp/RadishOS/actions/runs/51166648618): SUCCESS.
- M2 regression push run [51166630194](https://github.com/CelestialCorp/RadishOS/actions/runs/51166630194): SUCCESS.
- M2 regression pull-request run [51166648727](https://github.com/CelestialCorp/RadishOS/actions/runs/51166648727): SUCCESS.

Artifacts were downloaded and inspected; their ZIP SHA-256 digests are:

- M1 push artifact [17594060078](https://github.com/CelestialCorp/RadishOS/actions/runs/51166630227/artifacts/17594060078): `69c6855b77b88a0b8da1b38f7100c4a4e886ba4159d8cf24d63cd7903922acba`.
- M1 PR artifact [17593701842](https://github.com/CelestialCorp/RadishOS/actions/runs/51166648618/artifacts/17593701842): `a9e8864951f6db3ea650026d7576975aa3a88792edf5e167b85c4af20611bfbb`.
- M2 push artifact [17592257673](https://github.com/CelestialCorp/RadishOS/actions/runs/51166630194/artifacts/17592257673): `ace07c2c352dae1cfc206bf2989fc5da0e6250d430d19a22a856afd783266e51`.
- M2 PR artifact [17591359584](https://github.com/CelestialCorp/RadishOS/actions/runs/51166648727/artifacts/17591359584): `3cdd61cc2bc1c4d9408f753edf779970272d9c0b7c807e443bd92a3807d4db71`.

The inspected BIOS and UEFI positive logs contain all six M3 PASS markers (PMM, HHDM, PAGING, VMM, ADDRESS_SPACE, HEAP) followed by `RADISHOS:BOOT:PASS`. PMM free-page counts are unchanged after the complete test sequence: BIOS 56829 before/after; UEFI 44819 or 44805 depending on the firmware memory map. The negative page-fault image reports `RADISHOS:M3:PAGE_FAULT:FATAL` with CR2, error code and RIP, then enters the expected panic. The injected boot-failure and unhandled-UD2 regressions also behave as expected. The M2 GDB remote-stub smoke test passes.

### Follow-up hardening — secondary address-space upper half

A deeper regression review found that an earlier address-space test attempted to create a private mapping at a higher-half kernel virtual address. Since address-space destruction intentionally reclaims only owned lower-half page-table trees, that misuse could leave a private upper-half page-table tree unreclaimed. The test surfaced as PMM accounting failure <code>0x46</code>.

The fix rejects both map and unmap operations in the upper half whenever the supplied root is a secondary (non-boot) root. The shared kernel half is therefore immutable through secondary roots; private mappings remain in the lower half. Regression checks now verify both rejections, and the final memory test still requires exact PMM free-page accounting after teardown.

- Hardening: <code>0171cc6f50de4092c57372d51fc6708f9a2b623c</code>.
- Contract documentation: <code>4ec09d6c7bd07c47adb11adf2c89645111ada07c</code>.
- Final regression-test correction: <code>83d935b5de4273939679ee83da59174924d4a6dd</code>.

M3 is complete within the scope above. This does not claim user-mode memory, demand paging, copy-on-write, swap, slab allocation, SMP synchronization, DMA/IOMMU isolation, or physical-hardware certification. QEMU/OVMF results are virtual-platform evidence only. PR #1 remains Draft, open and unmerged; `main` was not modified.


## Final branch-head verification — 2026-12-22

The final M3 code and hardening were verified on branch head `61aa0c8a389c3ea192b5a1e4ce8170e5ed91bd40`. All four required workflows completed with conclusion SUCCESS on this exact head:

- M1 build/BIOS/UEFI push #551: [run 51170533224](https://github.com/CelestialCorp/RadishOS/actions/runs/51170533224).
- M1 build/BIOS/UEFI pull request #552: [run 51170544685](https://github.com/CelestialCorp/RadishOS/actions/runs/51170544685).
- M2 regression push #57: [run 51170533415](https://github.com/CelestialCorp/RadishOS/actions/runs/51170533415).
- M2 regression pull request #58: [run 51170544591](https://github.com/CelestialCorp/RadishOS/actions/runs/51170544591).

All four artifacts were downloaded, their ZIP SHA-256 values calculated, and their BIOS/UEFI, negative-test and M3 serial logs inspected:

- M1 push artifact [17595945044](https://github.com/CelestialCorp/RadishOS/actions/runs/51170533224/artifacts/17595945044): `50a67bae6192eec1edbf7b58ae169d79e51f4a01c29f47f52a203b4140380515`.
- M1 PR artifact [17594691708](https://github.com/CelestialCorp/RadishOS/actions/runs/51170544685/artifacts/17594691708): `ce2f43f2e7b1e738227cae2f30cc90eb4ae8083f7df8f1042f1914dc1363b13e`.
- M2 push artifact [17595845074](https://github.com/CelestialCorp/RadishOS/actions/runs/51170533415/artifacts/17595845074): `2d45be6aa90e21333dd4e9b455f1fa7200dac87153d781959c26848d0369466f`.
- M2 PR artifact [17592434911](https://github.com/CelestialCorp/RadishOS/actions/runs/51170544591/artifacts/17592434911): `45c77070c055176edc3517bf1eba4bc0867704cf8edeb3ede5d61a7702e1fa96`.

The positive BIOS and UEFI logs in all four artifacts contain PMM, HHDM, PAGING, VMM, ADDRESS_SPACE and HEAP PASS markers followed by `RADISHOS:BOOT:PASS`. PMM free-page accounting is balanced before/after the complete test sequence (BIOS 56829→56829; UEFI 44803–44804→same value). The negative page-fault image reports the fault address/CR2, error code and RIP and enters the expected panic. Injected boot failure, unarmed #UD, and the GDB remote-stub listener smoke test all pass.

This evidence covers the code commit and docs state at `61aa0c8`. Any later documentation-only commit leaves the tested source tree unchanged.

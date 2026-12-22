# M3 — Memory Management

**Status: IN PROGRESS.** The implementation is not complete until the exit criteria below pass on the final commit.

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

The implementation follows accepted ADR 0008 (higher-half ELF) and ADR 0017 (four-level paging; NX optional). PMM uses a bitmap sized from the memory map, with metadata stored in usable RAM and excluded from allocation. It reserves the first MiB and linked kernel physical image. Paging retains Limine's active CR3 and creates supervisor-only 4 KiB mappings; user and global-page flags are rejected. VMM only allocates virtual pages after the end of the HHDM span and before the kernel image base, and only maps PMM-owned frames. HHDM is used for page-table access. Address spaces share the upper half and start with an empty lower half; only software-owned lower-half page-table trees are reclaimed on destroy, never leaf data frames. Page faults are fatal in M3. The bootstrap heap allocates contiguous PMM pages through HHDM.

## Files

- [ ] docs/spec/memory-model.md
- [ ] docs/roadmap/m3-memory.md
- [ ] kernel/arch/x86_64/memory/paging.c/.h
- [ ] kernel/arch/x86_64/memory/tlb.c/.h
- [ ] kernel/arch/x86_64/memory/hhdm.c/.h
- [ ] kernel/mm/README.md
- [ ] kernel/mm/pmm.c/.h
- [ ] kernel/mm/vmm.c/.h
- [ ] kernel/mm/address_space.c/.h
- [ ] kernel/mm/page_fault.c/.h
- [ ] kernel/mm/heap.c/.h
- [ ] tests/kernel/test_memory.c

## Verification plan

- PMM: aligned allocation, contiguous allocation, free, duplicate-free rejection, and free-page accounting.
- HHDM: physical-to-virtual-to-physical round trip and rejection of non-HHDM kernel virtual addresses.
- Paging/VMM: map, translate, unmap, frame ownership, supervisor-only permissions, and rejection of HHDM/reserved ranges.
- Address spaces: create, kernel-half inheritance, empty lower half, forged-root rejection, active-root destroy rejection, private lower-half mapping, CR3 switch/restore, and teardown without freeing leaf frames.
- Heap: multi-page allocation, write/read, and release.
- Fault policy: unhandled vector 14 must report CR2 and enter panic.
- CI: pinned Clang/LLD build, existing host tests, QEMU BIOS and UEFI, plus all M1/M2 regressions.

## Exit criteria

- [ ] All assigned source and documentation files are integrated.
- [ ] PMM, paging, HHDM, TLB, VMM, address-space, page-fault, and heap tests pass.
- [ ] Positive BIOS and UEFI boot tests pass.
- [ ] Expected negative page-fault test passes.
- [ ] Existing M1/M2 positive and negative tests pass.
- [ ] CI push and pull-request runs succeed on the same final head commit.
- [ ] Artifacts and SHA-256 digests are recorded.
- [ ] No known blocking defect remains.

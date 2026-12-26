# RadishOS Memory Model

**Status:** M3 implementation contract; constrained by accepted ADR 0008 and ADR 0017.

## Address classes

- Physical addresses identify machine RAM or MMIO and are never interchangeable with C pointers.
- Kernel virtual addresses identify the active kernel address space.
- The Limine HHDM maps physical memory at a bootloader-provided offset. The offset is validated at boot and is not hard-coded. Reverse conversion rejects virtual addresses whose physical result is outside every memory-map region.
- The kernel ELF is linked in the higher half at 0xffffffff80000000; its physical load relationship follows boot/linker/limine-kernel.ld.

## Paging

The initial kernel uses four-level x86-64 paging and 4 KiB page-table leaves. The active CR3 and bootloader page tables remain authoritative during M3 bootstrap. Intermediate page tables are allocated from PMM and accessed through HHDM. User-accessible and global mappings are rejected. NX leaf flags are accepted only when CPUID advertises NX; NX is optional under ADR 0017.

## Physical memory

PMM consumes the validated memory-map view from M1. Only complete pages contained in MEMORY_REGION_USABLE entries may be allocated. The first MiB, the kernel physical image, and PMM bitmap storage are reserved. The bitmap is sized from the maximum memory-map end and stored in a contiguous usable range.

Allocation returns a physical page-aligned address, or zero on failure. Free operations validate alignment, range, and current allocation state; duplicate frees are rejected.

## Virtual memory

Paging provides map, unmap, and translate primitives for a supplied PML4 root. VMM wraps these operations for the current address space, rejects physical frames not currently allocated by PMM, and restricts dynamic mappings to the page-aligned interval after the HHDM span and before the higher-half kernel image. It invalidates the relevant TLB entry. Address-space objects allocate a new PML4, share upper-half kernel mappings, start with an empty lower half, and support switching CR3 back and forth. Paging operations through a secondary (non-boot) root may map and unmap only lower-half virtual addresses; the shared upper half cannot be modified through a secondary root. Destroying an address space releases only software-owned lower-half page-table pages and never assumes ownership of leaf data frames. Global-page mappings are rejected so a CR3 reload cannot retain stale translations across private address spaces.

## Kernel heap

The initial heap allocates a contiguous run of PMM pages and exposes the corresponding HHDM pointer. Each allocation stores a private header and is released as a whole run. This is intentionally a bootstrap allocator, not a slab allocator; slab and small-object optimization remain M4 work.

## Fault policy

M3 does not implement demand paging or recoverable user faults. A page fault is fatal and reports CR2, the page-fault error code, and the saved instruction pointer before entering the kernel panic path.

## Concurrency and security boundaries

M3 is single-CPU. PMM and heap operations are not SMP-safe; SMP synchronization belongs to the later SMP milestone. No user mappings, DMA isolation, IOMMU policy, or process isolation are claimed by this model.

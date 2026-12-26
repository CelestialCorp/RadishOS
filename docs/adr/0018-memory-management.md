# ADR 0018 — Initial Memory Management Architecture

**Status:** Accepted — approved by the project founder on 2026-12-22.

## Context

M3 needs a concrete memory-management contract before implementation. The existing accepted contracts require a higher-half kernel ELF (ADR 0008), four-level x86-64 paging, x86-64-v1 baseline, and optional NX (ADR 0017). Limine supplies the initial page tables, HHDM offset, and validated memory map.

## Decision

1. Keep the bootloader-provided CR3 and four-level paging hierarchy during M3 bootstrap.
2. Use 4 KiB page-table leaves for M3 mapping operations; recognize existing 2 MiB and 1 GiB mappings when translating.
3. Validate the bootloader-provided HHDM offset and use it for physical-memory access; never hard-code the offset. Reverse conversion must match a physical address inside a reported memory-map region.
4. Implement PMM with a bitmap sized from the maximum physical address in the boot memory map. Store the bitmap in usable RAM and reserve its backing pages, the first MiB, and the linked kernel image.
5. Keep page mappings supervisor-only in M3; reject both user-accessible and global-page mappings. VMM operates on the active address space and allocates only between the end of the HHDM span and the kernel image base; it rejects unallocated physical frames. Address-space objects validate their CR3 roots, copy upper-half kernel mappings, start with an empty lower half, and support CR3 switching. Destroy reclaims only software-owned lower-half page-table trees and never leaf data frames. Mapping and unmapping through a secondary root are restricted to lower-half addresses, protecting the shared upper-half kernel tables from mutation or orphaned private trees.
6. Treat unhandled page faults as fatal, reporting CR2, the error code, and RIP. Demand paging and user-fault recovery are deferred.
7. Implement the initial kernel heap as page-granular allocations backed by contiguous PMM frames and exposed through the HHDM. Slab allocation is deferred to M4.
8. Enable NXE only when CPUID reports NX and the EFER readback confirms NXE. NX remains optional under the accepted CPU baseline.
9. M3 is single-CPU; allocator synchronization, user mappings, DMA/IOMMU isolation, and SMP support are not claimed.

## Consequences

- M3 can exercise physical allocation, kernel mapping, address-space lifecycle, fatal page-fault diagnostics, and dynamic kernel allocation without introducing user mode.
- The initial heap may waste memory for small allocations; this is acceptable as a bootstrap design and must not be described as a slab allocator.
- PMM metadata consumes a contiguous usable-memory range. Initialization fails cleanly if no suitable range exists.
- Future user-space and SMP milestones must add explicit mapping permissions, ownership rules, and synchronization before enabling those capabilities.

## Alternatives considered

- A fixed-size PMM bitmap was rejected because it imposes an arbitrary physical-memory ceiling.
- Replacing CR3 during initial memory-manager setup was rejected because the bootloader's higher-half and HHDM mappings are already required for safe bootstrap.
- Demand paging and user mappings were deferred because they depend on later process and security work.

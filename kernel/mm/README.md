# RadishOS memory management (M3)

## Initialization order

After Limine boot information and CPU feature discovery:

1. x86_hhdm_init validates and records the bootloader-provided HHDM offset.
2. pmm_init creates a physical-frame bitmap in usable RAM, reserves its own storage and the linked kernel image, and exposes page allocation.
3. x86_paging_init validates the active four-level paging root without replacing the bootloader's CR3.
4. vmm_init enables current-address-space mapping operations.
5. heap_init enables page-granular kernel allocations backed by contiguous PMM frames.

The bootloader owns the initial page tables. M3 does not replace them during bootstrap.

## Contracts

- Physical addresses are byte addresses; page APIs require 4 KiB alignment.
- HHDM physical-to-virtual conversion is arithmetic; virtual-to-physical conversion also verifies that the resulting physical address falls inside a reported memory-map region.
- PMM returns zero on allocation failure. It allocates only complete pages described as MEMORY_REGION_USABLE.
- PMM reserves the first MiB, the linked kernel image, and its bitmap storage.
- The PMM bitmap is sized from the maximum physical address in the boot memory map. Its storage is carved from a usable region and remains reserved.
- Paging uses four levels, supervisor-only leaves, and the active bootloader page-table hierarchy. User and global-page mappings are intentionally rejected.
- VMM currently operates on the active CR3 and allocates only in the virtual interval after the HHDM span and before the higher-half kernel image. It refuses to map unallocated/reserved physical frames. Address spaces copy the upper-half kernel mappings and begin with an empty lower half. Mapping and unmapping through a secondary root is restricted to the lower half so shared kernel mappings cannot be modified or orphaned.
- Address-space destruction releases only software-owned lower-half page-table pages, not leaf data frames. The upper half remains shared and is never reclaimed by a single address-space destroy.
- Page faults are fatal in M3 and report CR2, the error code, and RIP.
- The kernel heap uses contiguous physical frames through the HHDM. Each allocation occupies whole pages; this initial allocator does not promise small-object packing or virtual guard pages.

## Limits and deferred work

- No user-mode mappings, demand paging, copy-on-write, swap, memory compression, NUMA, SMP locking, DMA/IOMMU isolation, or slab allocator.
- Large-page translation is recognized; M3 mapping APIs create 4 KiB leaves.
- NX is used only when CPUID reports it. The baseline CPU contract makes NX optional.
- The bootstrap allocator is single-CPU and must be replaced or protected before SMP allocation is enabled.

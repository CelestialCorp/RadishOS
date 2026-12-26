#ifndef RADISHOS_X86_64_PAGING_H
#define RADISHOS_X86_64_PAGING_H
#include <stdbool.h>
#include <stdint.h>
#define X86_PAGE_PRESENT (1ull << 0)
#define X86_PAGE_WRITE (1ull << 1)
#define X86_PAGE_USER (1ull << 2)
#define X86_PAGE_WRITE_THROUGH (1ull << 3)
#define X86_PAGE_CACHE_DISABLE (1ull << 4)
#define X86_PAGE_GLOBAL (1ull << 8)
#define X86_PAGE_LARGE (1ull << 7)
#define X86_PAGE_NO_EXECUTE (1ull << 63)
#define X86_PAGE_ADDRESS_MASK 0x000ffffffffff000ull
bool x86_paging_init(void);
uint64_t x86_paging_current_root_phys(void);
uint64_t *x86_paging_current_root(void);
bool x86_paging_nx_supported(void);
bool x86_paging_switch_to_kernel(void);
bool x86_paging_root_is_valid(uint64_t root_physical);
bool x86_paging_map_in_root(uint64_t *root, uint64_t virtual_address,
                            uint64_t physical_address, uint64_t flags);
bool x86_paging_map_mmio_in_root(uint64_t *root, uint64_t virtual_address,
                                 uint64_t physical_address, uint64_t flags);
bool x86_paging_unmap_in_root(uint64_t *root, uint64_t virtual_address,
                              uint64_t *physical_address);
bool x86_paging_translate_in_root(uint64_t *root, uint64_t virtual_address,
                                  uint64_t *physical_address, uint64_t *flags);
#endif

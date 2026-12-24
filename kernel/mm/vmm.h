#ifndef RADISHOS_KERNEL_MM_VMM_H
#define RADISHOS_KERNEL_MM_VMM_H
#include <stdbool.h>
#include <stdint.h>
#include "arch/x86_64/memory/paging.h"
bool vmm_init(void);
bool vmm_map_page(uint64_t virtual_address, uint64_t physical_address, uint64_t flags);
/* Map a device/firmware-provided physical range (MMIO). Unlike
 * vmm_map_page the frame is NOT owned by the PMM; the caller must
 * validate the range, its length and its lifetime. */
bool vmm_map_mmio(uint64_t virtual_address, uint64_t physical_address,
                  uint64_t flags);
bool vmm_unmap_page(uint64_t virtual_address, uint64_t *physical_address);
bool vmm_translate(uint64_t virtual_address, uint64_t *physical_address, uint64_t *flags);
#endif

#ifndef RADISHOS_X86_64_HHDM_H
#define RADISHOS_X86_64_HHDM_H
#include <stdbool.h>
#include <stdint.h>
bool x86_hhdm_init(void);
bool x86_hhdm_is_initialized(void);
void *x86_hhdm_phys_to_virt(uint64_t physical_address);
bool x86_hhdm_virt_to_phys(const void *virtual_address, uint64_t *physical_address);
uint64_t x86_hhdm_offset(void);
#endif

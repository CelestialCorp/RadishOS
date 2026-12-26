#ifndef RADISHOS_KERNEL_MM_ADDRESS_SPACE_H
#define RADISHOS_KERNEL_MM_ADDRESS_SPACE_H
#include <stdbool.h>
#include <stdint.h>
typedef struct {
    uint64_t root_physical;
    uint64_t *root_virtual;
    bool valid;
} address_space_t;
bool address_space_create(address_space_t *space);
bool address_space_destroy(address_space_t *space);
bool address_space_switch(const address_space_t *space);
/* M5 user-half helpers: map/unmap/translate pages of a process address
 * space. User mappings must carry X86_PAGE_USER and live below
 * 0x0000800000000000; the paging layer enforces both. */
bool address_space_map_user_page(address_space_t *space, uint64_t virtual_address,
                                 uint64_t physical_address, uint64_t flags);
bool address_space_unmap_user_page(address_space_t *space, uint64_t virtual_address,
                                   uint64_t *physical_address);
bool address_space_translate(const address_space_t *space, uint64_t virtual_address,
                             uint64_t *physical_address, uint64_t *flags);
#endif

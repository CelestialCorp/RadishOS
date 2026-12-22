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
#endif

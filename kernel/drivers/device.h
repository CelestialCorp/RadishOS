#ifndef RADISHOS_KERNEL_DRIVERS_DEVICE_H
#define RADISHOS_KERNEL_DRIVERS_DEVICE_H

#include <stdbool.h>
#include <stdint.h>

#include "capability/object.h"

/* Kernel device object backing a RADISH_OBJECT_DEVICE capability.
 * Grants of this object are what user space (init) may use for
 * device_query; they never confer MMIO, IRQ or DMA access. */

typedef struct device_object {
    kernel_object_t object; /* type == RADISH_OBJECT_DEVICE */
    uint32_t kind;          /* RADISH_DEVICE_* (shared/protocol.h) */
    uint32_t flags;         /* reserved, zero */
    uint64_t block_size;    /* logical block size, 0 if none */
    uint64_t block_count;   /* total blocks, 0 if none */
} device_object_t;

device_object_t *device_object_create(uint32_t kind, uint32_t flags,
                                      uint64_t block_size,
                                      uint64_t block_count);

#endif /* RADISHOS_KERNEL_DRIVERS_DEVICE_H */

#include "device.h"

#include <abi/capability.h>

#include "mm/heap.h"

static void device_object_release(kernel_object_t *object)
{
    device_object_t *device = (device_object_t *)object;
    (void)heap_free(device);
}

device_object_t *device_object_create(uint32_t kind, uint32_t flags,
                                      uint64_t block_size,
                                      uint64_t block_count)
{
    device_object_t *device = (device_object_t *)heap_alloc(sizeof(*device));
    if (device == 0) return 0;
    kernel_object_init(&device->object, RADISH_OBJECT_DEVICE,
                       device_object_release);
    device->kind = kind;
    device->flags = flags;
    device->block_size = block_size;
    device->block_count = block_count;
    return device;
}

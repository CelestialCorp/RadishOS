#ifndef RADISHOS_KERNEL_DRIVERS_BLOCK_VIRTIO_BLK_H
#define RADISHOS_KERNEL_DRIVERS_BLOCK_VIRTIO_BLK_H

#include <stdbool.h>
#include <stdint.h>

#include "capability/object.h"
#include "drivers/dma/buffer.h"

/* Bootstrap VirtIO Block driver (kernel space, ADR 0006).
 *
 * Modern virtio-pci (device id 0x1042), MMIO capability layout,
 * single request virtqueue, polling with a bounded timeout, no
 * interrupts, no user-space mapping of registers or DMA memory.
 * Legacy virtio (0x1001) is detected and reported as unsupported.
 *
 * Returns: RADISH_OK / RADISH_ERR_* (int64_t semantics for read). */

#define VIRTIO_MMIO_WINDOW_BASE 0xffffffff00000000ull
#define VIRTIO_MMIO_WINDOW_PAGES 8u /*32 KiB mapped window */

bool virtio_blk_init(void);   /* probe + full device setup (idempotent) */
bool virtio_blk_present(void);
uint64_t virtio_blk_capacity_sectors(void);
uint64_t virtio_blk_block_size(void);

/* Read `count` sectors starting at `sector` into a DMA buffer whose
 * direction allows device writes. Validates buffer state, size and
 * overflow; a sector range past capacity is submitted to the device
 * so the completion-error path is exercised (returns
 * RADISH_ERR_IO). Returns RADISH_OK on completion. */
int64_t virtio_blk_read(uint64_t sector, uint32_t count,
                        dma_buffer_t *buffer);

/* RADISH_OBJECT_DEVICE instance for capability grants (0 until the
 * device is fully initialized). */
kernel_object_t *virtio_blk_device_object(void);

#endif /* RADISHOS_KERNEL_DRIVERS_BLOCK_VIRTIO_BLK_H */

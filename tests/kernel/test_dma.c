#include <stdbool.h>
#include <stdint.h>

#include "debug/serial.h"
#include "drivers/block/virtio_blk.h"
#include "drivers/dma/buffer.h"
#include "abi/errors.h"
#include "test.h"

/* M5f: DMA buffer contract units + VirtIO Block QEMU integration
 * (docs/spec/dma-model.md, ADR 0006). Fail codes 0xea..0xf6. */

static uint64_t pattern_byte(uint64_t sector, uint64_t offset)
{
    return (uint8_t)(sector + offset);
}

static void dma_units(void)
{
    /* allocation contract */
    dma_buffer_t *buffer = dma_buffer_alloc(512, DMA_DIRECTION_DEVICE_WRITE);
    if (buffer == 0) kernel_test_fail(0xeau);
    if (buffer->size != 512 || buffer->phys == 0 || buffer->virt == 0)
        kernel_test_fail(0xebu);
    if ((buffer->phys & 0xfffu) != 0u) kernel_test_fail(0xecu);
    if (dma_buffer_in_flight(buffer)) kernel_test_fail(0xedu);

    /* invalid sizes / directions are rejected */
    if (dma_buffer_alloc(0, DMA_DIRECTION_DEVICE_WRITE) != 0)
        kernel_test_fail(0xeeu);
    if (dma_buffer_alloc(DMA_BUFFER_MAX_SIZE + 1u,
                         DMA_DIRECTION_DEVICE_WRITE) != 0)
        kernel_test_fail(0xefu);
    if (dma_buffer_alloc(513, DMA_DIRECTION_DEVICE_WRITE) != 0)
        kernel_test_fail(0xf0u);
    if (dma_buffer_alloc(512, (dma_direction_t)99) != 0)
        kernel_test_fail(0xf1u);

    /* direction gate */
    if (!dma_buffer_allows(buffer, DMA_DIRECTION_DEVICE_WRITE))
        kernel_test_fail(0xf2u);
    if (dma_buffer_allows(buffer, DMA_DIRECTION_DEVICE_READ))
        kernel_test_fail(0xf3u);

    /* lifecycle: submit, double submit, duplicate completion, free */
    if (!dma_buffer_submit(buffer)) kernel_test_fail(0xf4u);
    if (dma_buffer_submit(buffer)) kernel_test_fail(0xf5u); /* double */
    if (dma_buffer_free(buffer)) kernel_test_fail(0xf6u);  /* in flight */
    if (!dma_buffer_complete(buffer)) kernel_test_fail(0xf7u);
    if (dma_buffer_complete(buffer)) kernel_test_fail(0xf8u); /* dup */
    if (!dma_buffer_free(buffer)) kernel_test_fail(0xf9u);
    if (dma_buffer_free(buffer)) kernel_test_fail(0xfau); /* double free */
    if (dma_buffer_in_flight(buffer)) kernel_test_fail(0xfbu);
    if (dma_buffer_submit(buffer)) kernel_test_fail(0x10bu); /* stale pointer */
    if (dma_buffer_allows(buffer, DMA_DIRECTION_DEVICE_WRITE))
        kernel_test_fail(0x10cu);

    serial_write("RADISHOS:M5:DMA:PASS\n");
}

static void virtio_units(void)
{
    if (!virtio_blk_present()) {
        /* Absent device is a valid, tested state (runner boots one
         * image without a drive). */
        serial_write("RADISHOS:M5:VIRTIO:ABSENT\n");
        return;
    }
    if (virtio_blk_capacity_sectors() == 0u) kernel_test_fail(0xfcu);
    if (virtio_blk_block_size() != 512u) kernel_test_fail(0xfdu);
    if (virtio_blk_device_object() == 0) kernel_test_fail(0xfeu);

    dma_buffer_t *sector0 =
        dma_buffer_alloc(512, DMA_DIRECTION_DEVICE_WRITE);
    dma_buffer_t *two =
        dma_buffer_alloc(1024, DMA_DIRECTION_BIDIRECTIONAL);
    dma_buffer_t *tx = dma_buffer_alloc(512, DMA_DIRECTION_DEVICE_READ);
    if (sector0 == 0 || two == 0 || tx == 0) kernel_test_fail(0xffu);

    /* invalid buffers/descriptors are rejected before any DMA */
    if (virtio_blk_read(0, 1, 0) != RADISH_ERR_INVALID)
        kernel_test_fail(0x100u);
    if (virtio_blk_read(0, 0, sector0) != RADISH_ERR_INVALID)
        kernel_test_fail(0x101u);
    if (virtio_blk_read(0, 3, sector0) != RADISH_ERR_INVALID)
        kernel_test_fail(0x102u); /*1536 > 512 */
    if (virtio_blk_read(UINT64_MAX, 2, two) != RADISH_ERR_INVALID)
        kernel_test_fail(0x103u); /* sector + count overflow */
    if (virtio_blk_read(0, 1, tx) != RADISH_ERR_DENIED)
        kernel_test_fail(0x104u); /* device-read direction gate */
    serial_write("RADISHOS:M5:VIRTIO:VALIDATION:PASS\\n");

    /* deterministic pattern image: byte = (sector + offset) & 0xff */
    if (virtio_blk_read(0, 1, sector0) != RADISH_OK)
        kernel_test_fail(0x105u);
    const volatile uint8_t *bytes = (const volatile uint8_t *)sector0->virt;
    for (uint64_t i = 0; i < 512u; ++i)
        if (bytes[i] != pattern_byte(0, i)) kernel_test_fail(0x106u);
    serial_write("RADISHOS:M5:VIRTIO:READ1:PASS\\n");

    if (virtio_blk_read(3, 2, two) != RADISH_OK)
        kernel_test_fail(0x107u);
    bytes = (const volatile uint8_t *)two->virt;
    for (uint64_t i = 0; i < 1024u; ++i)
        if (bytes[i] != pattern_byte(3 + i / 512u, i % 512u))
            kernel_test_fail(0x108u);
    serial_write("RADISHOS:M5:VIRTIO:READ2:PASS\\n");

    /* device error path: out-of-range sector reaches the device and
     * completes with an I/O error status */
    if (virtio_blk_read(virtio_blk_capacity_sectors() + 1000u, 1, sector0) !=
        RADISH_ERR_IO)
        kernel_test_fail(0x109u);
    serial_write("RADISHOS:M5:VIRTIO:ERROR:PASS\\n");

    if (!dma_buffer_free(sector0) || !dma_buffer_free(two) ||
        !dma_buffer_free(tx))
        kernel_test_fail(0x10au);

    serial_write("RADISHOS:M5:VIRTIO:PASS\n");
}

void kernel_dma_test_run(void)
{
    dma_units();
    virtio_units();
}

#ifndef RADISHOS_KERNEL_DRIVERS_DMA_BUFFER_H
#define RADISHOS_KERNEL_DRIVERS_DMA_BUFFER_H

#include <stdbool.h>
#include <stdint.h>

/* M5 DMA buffer contract (docs/spec/dma-model.md, ADR 0006).
 *
 * Every buffer has an explicit owner (the kernel driver layer),
 * direction, length, alignment, physical contiguity, mapping and
 * lifecycle. Each buffer is a dedicated kernel page (physically
 * contiguous by construction): pages are never mapped into user
 * space, never accept user-supplied physical addresses, and are not
 * freed or reused until the device has verifiably completed or the
 * request was cancelled.
 *
 * Without an active, verified IOMMU this provides robustness and
 * logical confinement only — NOT hardware DMA isolation. The QEMU
 * bootstrap device is treated as trusted (ADR 0006). */

typedef enum dma_direction {
    DMA_DIRECTION_DEVICE_READ = 1,  /* device reads the buffer (TX) */
    DMA_DIRECTION_DEVICE_WRITE = 2, /* device writes the buffer (RX) */
    DMA_DIRECTION_BIDIRECTIONAL = 3
} dma_direction_t;

typedef struct dma_buffer {
    uint64_t magic;            /* alive marker: detects use-after-free */
    void *virt;                /* HHDM virtual address (kernel only) */
    uint64_t phys;             /* physical address handed to the device */
    uint64_t size;             /* length in bytes */
    dma_direction_t direction;
    bool allocated;            /* ownership: kernel holds the page */
    bool in_flight;            /* ownership transferred to the device */
} dma_buffer_t;

/* M5 limit: one page keeps every buffer physically contiguous
 * without an order-N allocator. The M5 metadata uses a fixed pool of
 * 64 descriptor tombstones; freed descriptor slots are not reused, so
 * stale pointers cannot alias a later buffer. The DMA page itself is
 * returned on free. Pool exhaustion returns null. */
#define DMA_BUFFER_MAGIC 0x444d414255463035ull /* "DMABUF05" */
#define DMA_BUFFER_MAX_SIZE 4096u
#define DMA_BUFFER_ALIGNMENT 8u

/* Validate direction/size/alignment and allocate a descriptor plus
 * a dedicated zeroed page. size must be non-zero, <=
 * DMA_BUFFER_MAX_SIZE and a multiple of DMA_BUFFER_ALIGNMENT;
 * direction must be a defined enum value. */
dma_buffer_t *dma_buffer_alloc(uint64_t size, dma_direction_t direction);

/* Lifecycle: free fails while a request is in flight or when the
 * descriptor was already released (use-after-free). */
bool dma_buffer_free(dma_buffer_t *buffer);

/* submit fails on double submit; complete fails unless a submit is
 * in flight (duplicate completions are rejected). */
bool dma_buffer_submit(dma_buffer_t *buffer);
bool dma_buffer_complete(dma_buffer_t *buffer);

/* Direction gate: a device WRITE (RX) request needs DEVICE_WRITE or
 * BIDIRECTIONAL ownership, a device READ (TX) needs DEVICE_READ or
 * BIDIRECTIONAL. */
bool dma_buffer_allows(const dma_buffer_t *buffer, dma_direction_t needed);

bool dma_buffer_in_flight(const dma_buffer_t *buffer);

#endif /* RADISHOS_KERNEL_DRIVERS_DMA_BUFFER_H */

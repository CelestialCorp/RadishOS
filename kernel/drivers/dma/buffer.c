#include "buffer.h"

#include "arch/x86_64/memory/hhdm.h"

#include "mm/pmm.h"

#include "proc/sync.h"

/* Descriptors are stable tombstones: after free, a slot is never reused.
 * This makes double-free/use-after-free checks meaningful for the pointer
 * API. The pool is deliberately bounded for the M5 bootstrap driver path. */
#define DMA_BUFFER_DESCRIPTOR_MAX 64u
static dma_buffer_t descriptor_pool[DMA_BUFFER_DESCRIPTOR_MAX];
static bool descriptor_used[DMA_BUFFER_DESCRIPTOR_MAX];

static bool direction_valid(dma_direction_t direction)
{
    return direction == DMA_DIRECTION_DEVICE_READ ||
           direction == DMA_DIRECTION_DEVICE_WRITE ||
           direction == DMA_DIRECTION_BIDIRECTIONAL;
}

static bool buffer_alive(const dma_buffer_t *buffer)
{
    return buffer != 0 && buffer->magic == DMA_BUFFER_MAGIC &&
           buffer->allocated;
}

dma_buffer_t *dma_buffer_alloc(uint64_t size, dma_direction_t direction)
{
    if (size == 0u || size > DMA_BUFFER_MAX_SIZE) return 0;
    if ((size % DMA_BUFFER_ALIGNMENT) != 0u) return 0;
    if (!direction_valid(direction)) return 0;
    uint64_t physical = pmm_alloc_page();
    if (physical == 0) return 0;
    void *virt = (void *)x86_hhdm_phys_to_virt(physical);
    if (virt == 0) {
        (void)pmm_free_page(physical);
        return 0;
    }
    irq_flags_t irq = irq_save();
    dma_buffer_t *buffer = 0;
    uint32_t slot = DMA_BUFFER_DESCRIPTOR_MAX;
    for (uint32_t i = 0; i < DMA_BUFFER_DESCRIPTOR_MAX; ++i) {
        if (!descriptor_used[i]) {
            descriptor_used[i] = true;
            buffer = &descriptor_pool[i];
            slot = i;
            break;
        }
    }
    if (buffer == 0) {
        irq_restore(irq);
        (void)pmm_free_page(physical);
        return 0;
    }
    /* Explicit zeroing: the device must never see stale frames. */
    volatile uint8_t *bytes = (volatile uint8_t *)virt;
    for (uint64_t i = 0; i < DMA_BUFFER_MAX_SIZE; ++i) bytes[i] = 0;
    buffer->magic = DMA_BUFFER_MAGIC;
    buffer->virt = virt;
    buffer->phys = physical;
    buffer->size = size;
    buffer->direction = direction;
    buffer->allocated = true;
    buffer->in_flight = false;
    irq_restore(irq);
    (void)slot;
    return buffer;
}

bool dma_buffer_free(dma_buffer_t *buffer)
{
    irq_flags_t irq = irq_save();
    if (!buffer_alive(buffer) || buffer->in_flight) {
        irq_restore(irq);
        return false;
    }
    uint64_t physical = buffer->phys;
    /* Keep the descriptor tombstone allocated forever; only the DMA
     * page is returned. A stale pointer therefore cannot alias a new
     * buffer descriptor after this call. */
    buffer->magic = 0;
    buffer->allocated = false;
    buffer->in_flight = false;
    buffer->virt = 0;
    buffer->phys = 0;
    buffer->size = 0;
    irq_restore(irq);
    return pmm_free_page(physical);
}

bool dma_buffer_submit(dma_buffer_t *buffer)
{
    irq_flags_t irq = irq_save();
    if (!buffer_alive(buffer) || buffer->in_flight) {
        irq_restore(irq);
        return false;
    }
    buffer->in_flight = true;
    irq_restore(irq);
    return true;
}

bool dma_buffer_complete(dma_buffer_t *buffer)
{
    irq_flags_t irq = irq_save();
    if (!buffer_alive(buffer) || !buffer->in_flight) {
        irq_restore(irq);
        return false;
    }
    buffer->in_flight = false;
    irq_restore(irq);
    return true;
}

bool dma_buffer_allows(const dma_buffer_t *buffer, dma_direction_t needed)
{
    irq_flags_t irq = irq_save();
    bool allowed = buffer_alive(buffer) &&
                   (((int)buffer->direction & (int)needed) == (int)needed);
    irq_restore(irq);
    return allowed;
}

bool dma_buffer_in_flight(const dma_buffer_t *buffer)
{
    irq_flags_t irq = irq_save();
    bool in_flight = buffer_alive(buffer) && buffer->in_flight;
    irq_restore(irq);
    return in_flight;
}

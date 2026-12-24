#include "buffer.h"

#include "arch/x86_64/memory/hhdm.h"
#include "mm/heap.h"
#include "mm/pmm.h"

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
    dma_buffer_t *buffer = (dma_buffer_t *)heap_alloc(sizeof(dma_buffer_t));
    if (buffer == 0) {
        (void)pmm_free_page(physical);
        return 0;
    }
    void *virt = (void *)x86_hhdm_phys_to_virt(physical);
    if (virt == 0) {
        (void)pmm_free_page(physical);
        (void)heap_free(buffer);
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
    return buffer;
}

bool dma_buffer_free(dma_buffer_t *buffer)
{
    if (!buffer_alive(buffer)) return false;      /* double/after free */
    if (buffer->in_flight) return false;          /* device still owns it */
    uint64_t physical = buffer->phys;
    buffer->magic = 0;                            /* poison before release */
    buffer->allocated = false;
    buffer->in_flight = false;
    buffer->virt = 0;
    buffer->phys = 0;
    buffer->size = 0;
    (void)heap_free(buffer);
    return pmm_free_page(physical);
}

bool dma_buffer_submit(dma_buffer_t *buffer)
{
    if (!buffer_alive(buffer)) return false;
    if (buffer->in_flight) return false;          /* double submit */
    buffer->in_flight = true;
    return true;
}

bool dma_buffer_complete(dma_buffer_t *buffer)
{
    if (!buffer_alive(buffer)) return false;
    if (!buffer->in_flight) return false;         /* duplicate completion */
    buffer->in_flight = false;
    return true;
}

bool dma_buffer_allows(const dma_buffer_t *buffer, dma_direction_t needed)
{
    if (!buffer_alive(buffer)) return false;
    return ((int)buffer->direction & (int)needed) == (int)needed;
}

bool dma_buffer_in_flight(const dma_buffer_t *buffer)
{
    return buffer_alive(buffer) && buffer->in_flight;
}

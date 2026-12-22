#include "heap.h"
#include "pmm.h"
#include "arch/x86_64/memory/hhdm.h"
#include <kernel/limits.h>
#include <stdint.h>
typedef struct {
    uint64_t magic;
    uint64_t physical;
    uint64_t pages;
} heap_header_t;
#define HEAP_MAGIC 0x5241444953484845ull
static bool initialized;
bool heap_init(void)
{
    initialized = pmm_is_initialized() && x86_hhdm_is_initialized();
    return initialized;
}
void *heap_alloc(size_t size)
{
    if (!initialized || size == 0 ||
        (uint64_t)size > UINT64_MAX - sizeof(heap_header_t) - (KERNEL_PAGE_SIZE - 1u))
        return 0;
    uint64_t bytes = (uint64_t)size + sizeof(heap_header_t);
    uint64_t pages = (bytes + KERNEL_PAGE_SIZE - 1u) / KERNEL_PAGE_SIZE;
    uint64_t physical = pmm_alloc_contiguous(pages, 1u);
    if (physical == 0) return 0;
    heap_header_t *header = (heap_header_t *)x86_hhdm_phys_to_virt(physical);
    if (header == 0) {
        (void)pmm_free_contiguous(physical, pages);
        return 0;
    }
    header->magic = HEAP_MAGIC;
    header->physical = physical;
    header->pages = pages;
    return (void *)(header + 1);
}
void *heap_calloc(size_t count, size_t size)
{
    if (count == 0 || size == 0 || count > SIZE_MAX / size) return 0;
    size_t total = count * size;
    uint8_t *memory = (uint8_t *)heap_alloc(total);
    if (memory == 0) return 0;
    for (size_t i = 0; i < total; ++i) memory[i] = 0;
    return memory;
}
bool heap_free(void *pointer)
{
    if (!initialized || pointer == 0) return false;
    uint64_t pointer_physical;
    if (!x86_hhdm_virt_to_phys(pointer, &pointer_physical) ||
        pointer_physical < sizeof(heap_header_t)) return false;
    uint64_t header_physical = pointer_physical - sizeof(heap_header_t);
    if ((header_physical & ((uint64_t)KERNEL_PAGE_SIZE - 1u)) != 0) return false;
    heap_header_t *header = (heap_header_t *)x86_hhdm_phys_to_virt(header_physical);
    if (header == 0 || header->magic != HEAP_MAGIC ||
        header->physical != header_physical || header->pages == 0) return false;
    uint64_t pages = header->pages;
    return pmm_free_contiguous(header_physical, pages);
}

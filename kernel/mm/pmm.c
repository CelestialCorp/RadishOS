#include "pmm.h"
#include "boot/memory_map.h"
#include "arch/x86_64/memory/hhdm.h"
#include <kernel/limits.h>
#include <stdint.h>
#define PAGE_MASK ((uint64_t)KERNEL_PAGE_SIZE - 1ull)
#define KERNEL_LOAD_PHYS 0x00100000ull
#define KERNEL_LINK_VMA 0xffffffff80000000ull
extern char _kernel_start[];
extern char _kernel_end[];
static uint8_t *bitmap;
static uint64_t page_count;
static uint64_t bitmap_physical;
static uint64_t bitmap_end;
static uint64_t kernel_physical_start;
static uint64_t kernel_physical_end;
static uint64_t free_pages;
static bool initialized;
static bool bit_is_used(uint64_t page)
{
    return (bitmap[page >> 3] & (uint8_t)(1u << (page & 7u))) != 0;
}
static void bit_set(uint64_t page)
{
    bitmap[page >> 3] |= (uint8_t)(1u << (page & 7u));
}
static void bit_clear(uint64_t page)
{
    bitmap[page >> 3] &= (uint8_t)~(uint8_t)(1u << (page & 7u));
}
static bool page_is_usable(uint64_t physical)
{
    if ((physical & PAGE_MASK) != 0 || physical > UINT64_MAX - KERNEL_PAGE_SIZE)
        return false;
    uint64_t end = physical + KERNEL_PAGE_SIZE;
    if (physical < 0x100000ull ||
        (physical < kernel_physical_end && kernel_physical_start < end) ||
        (physical < bitmap_end && bitmap_physical < end))
        return false;
    for (size_t i = 0; i < memory_map_count(); ++i) {
        const memory_region_t *region = memory_map_get(i);
        if (region == 0 || region->type != MEMORY_REGION_USABLE ||
            region->base > UINT64_MAX - region->length) continue;
        if (physical >= region->base &&
            end <= region->base + region->length) return true;
    }
    return false;
}
bool pmm_init(void)
{
    initialized = false;
    bitmap = 0;
    page_count = 0;
    bitmap_physical = 0;
    bitmap_end = 0;
    kernel_physical_start = 0;
    kernel_physical_end = 0;
    free_pages = 0;
    if (!x86_hhdm_is_initialized() || memory_map_count() == 0) return false;
    uint64_t max_address = 0;
    for (size_t i = 0; i < memory_map_count(); ++i) {
        const memory_region_t *region = memory_map_get(i);
        if (region == 0 || region->length == 0 ||
            region->base > UINT64_MAX - region->length) return false;
        uint64_t end = region->base + region->length;
        if (end > max_address) max_address = end;
    }
    if (max_address > UINT64_MAX - PAGE_MASK) return false;
    page_count = (max_address + PAGE_MASK) / KERNEL_PAGE_SIZE;
    if (page_count == 0 || page_count > UINT64_MAX - 7u) return false;
    uint64_t bitmap_bytes_u64 = (page_count + 7u) / 8u;
    if (bitmap_bytes_u64 > SIZE_MAX || bitmap_bytes_u64 > UINT64_MAX - PAGE_MASK)
        return false;
    uint64_t bitmap_storage_bytes =
        ((bitmap_bytes_u64 + PAGE_MASK) / KERNEL_PAGE_SIZE) * KERNEL_PAGE_SIZE;
    kernel_physical_start = KERNEL_LOAD_PHYS +
        ((uint64_t)(uintptr_t)_kernel_start - KERNEL_LINK_VMA);
    kernel_physical_end = KERNEL_LOAD_PHYS +
        ((uint64_t)(uintptr_t)_kernel_end - KERNEL_LINK_VMA);
    if (kernel_physical_end <= kernel_physical_start) return false;
    bool found = false;
    for (size_t i = 0; i < memory_map_count(); ++i) {
        const memory_region_t *region = memory_map_get(i);
        if (region == 0 || region->type != MEMORY_REGION_USABLE ||
            region->base > UINT64_MAX - region->length) continue;
        uint64_t start = region->base < 0x100000ull ? 0x100000ull : region->base;
        if (start > UINT64_MAX - PAGE_MASK) continue;
        start = (start + PAGE_MASK) & ~PAGE_MASK;
        uint64_t end = (region->base + region->length) & ~PAGE_MASK;
        if (start > UINT64_MAX - bitmap_storage_bytes) continue;
        if (start < kernel_physical_end &&
            kernel_physical_start < start + bitmap_storage_bytes) {
            if (kernel_physical_end > UINT64_MAX - PAGE_MASK) continue;
            start = (kernel_physical_end + PAGE_MASK) & ~PAGE_MASK;
        }
        if (end >= start && end - start >= bitmap_storage_bytes) {
            bitmap_physical = start;
            bitmap_end = start + bitmap_storage_bytes;
            found = true;
            break;
        }
    }
    if (!found) return false;
    bitmap = (uint8_t *)x86_hhdm_phys_to_virt(bitmap_physical);
    if (bitmap == 0) return false;
    for (uint64_t i = 0; i < bitmap_bytes_u64; ++i) bitmap[i] = 0xffu;
    for (size_t i = 0; i < memory_map_count(); ++i) {
        const memory_region_t *region = memory_map_get(i);
        if (region == 0 || region->type != MEMORY_REGION_USABLE ||
            region->base > UINT64_MAX - region->length) continue;
        uint64_t start = (region->base + PAGE_MASK) & ~PAGE_MASK;
        uint64_t end = (region->base + region->length) & ~PAGE_MASK;
        if (start < 0x100000ull) start = 0x100000ull;
        for (uint64_t address = start; address < end; address += KERNEL_PAGE_SIZE) {
            if (address < kernel_physical_end && kernel_physical_start < address + KERNEL_PAGE_SIZE)
                continue;
            if (address < bitmap_end && bitmap_physical < address + KERNEL_PAGE_SIZE)
                continue;
            uint64_t index = address / KERNEL_PAGE_SIZE;
            if (index < page_count && bit_is_used(index)) {
                bit_clear(index);
                ++free_pages;
            }
        }
    }
    if (free_pages == 0) {
        bitmap = 0;
        page_count = 0;
        bitmap_physical = 0;
        bitmap_end = 0;
        kernel_physical_start = 0;
        kernel_physical_end = 0;
        return false;
    }
    initialized = true;
    return true;
}
bool pmm_is_initialized(void) { return initialized; }
uint64_t pmm_alloc_contiguous(uint64_t count, uint64_t alignment_pages)
{
    if (!initialized || count == 0 || count > page_count) return 0;
    if (alignment_pages == 0) alignment_pages = 1;
    for (uint64_t start = 0; start <= page_count - count; ++start) {
        if ((start % alignment_pages) != 0) continue;
        uint64_t i = 0;
        while (i < count && !bit_is_used(start + i)) ++i;
        if (i != count) { start += i; continue; }
        uint64_t physical = start * KERNEL_PAGE_SIZE;
        bool valid = true;
        for (uint64_t j = 0; j < count; ++j)
            if (!page_is_usable(physical + j * KERNEL_PAGE_SIZE)) { valid = false; break; }
        if (!valid) continue;
        for (uint64_t j = 0; j < count; ++j) bit_set(start + j);
        free_pages -= count;
        return physical;
    }
    return 0;
}
uint64_t pmm_alloc_page(void) { return pmm_alloc_contiguous(1u, 1u); }
bool pmm_free_contiguous(uint64_t physical, uint64_t count)
{
    if (!initialized || count == 0 || (physical & PAGE_MASK) != 0 ||
        physical / KERNEL_PAGE_SIZE > page_count ||
        count > page_count - physical / KERNEL_PAGE_SIZE) return false;
    uint64_t first = physical / KERNEL_PAGE_SIZE;
    for (uint64_t i = 0; i < count; ++i)
        if (!bit_is_used(first + i) ||
            !page_is_usable(physical + i * KERNEL_PAGE_SIZE)) return false;
    for (uint64_t i = 0; i < count; ++i) bit_clear(first + i);
    free_pages += count;
    return true;
}
bool pmm_free_page(uint64_t physical) { return pmm_free_contiguous(physical, 1u); }
bool pmm_is_allocated_page(uint64_t physical)
{
    if (!initialized || (physical & PAGE_MASK) != 0 ||
        physical / KERNEL_PAGE_SIZE >= page_count) return false;
    return bit_is_used(physical / KERNEL_PAGE_SIZE) && page_is_usable(physical);
}
uint64_t pmm_free_pages(void) { return initialized ? free_pages : 0; }
uint64_t pmm_total_pages(void) { return initialized ? page_count : 0; }

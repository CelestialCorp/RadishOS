#include "vmm.h"
#include "pmm.h"
#include "boot/boot_info.h"
#include "boot/memory_map.h"
#include "arch/x86_64/memory/paging.h"
#define KERNEL_VIRTUAL_BASE 0xffffffff80000000ull
#define PAGE_MASK 0xfffull
static bool initialized;
static bool dynamic_range_available(void)
{
    const boot_info_t *info = boot_info_get();
    if (info == 0) return false;
    uint64_t max_end = 0;
    for (size_t i = 0; i < memory_map_count(); ++i) {
        const memory_region_t *region = memory_map_get(i);
        if (region == 0 || region->base > UINT64_MAX - region->length) return false;
        uint64_t end = region->base + region->length;
        if (end > max_end) max_end = end;
    }
    if (max_end > UINT64_MAX - info->hhdm_offset) return false;
    uint64_t hhdm_end = info->hhdm_offset + max_end;
    if (hhdm_end > UINT64_MAX - PAGE_MASK) return false;
    hhdm_end = (hhdm_end + PAGE_MASK) & ~PAGE_MASK;
    return hhdm_end < KERNEL_VIRTUAL_BASE;
}
static bool dynamic_virtual_address(uint64_t address)
{
    if ((address & PAGE_MASK) != 0) return false;
    const boot_info_t *info = boot_info_get();
    if (info == 0) return false;
    uint64_t max_end = 0;
    for (size_t i = 0; i < memory_map_count(); ++i) {
        const memory_region_t *region = memory_map_get(i);
        if (region == 0 || region->base > UINT64_MAX - region->length) return false;
        uint64_t end = region->base + region->length;
        if (end > max_end) max_end = end;
    }
    if (max_end > UINT64_MAX - info->hhdm_offset) return false;
    uint64_t hhdm_end = info->hhdm_offset + max_end;
    if (hhdm_end > UINT64_MAX - PAGE_MASK) return false;
    hhdm_end = (hhdm_end + PAGE_MASK) & ~PAGE_MASK;
    return address >= hhdm_end && address < KERNEL_VIRTUAL_BASE;
}
bool vmm_init(void)
{
    initialized = pmm_is_initialized() &&
                 x86_paging_current_root() != 0 &&
                 dynamic_range_available();
    return initialized;
}
bool vmm_map_page(uint64_t virtual_address, uint64_t physical_address, uint64_t flags)
{
    if (!initialized || !dynamic_virtual_address(virtual_address) ||
        !pmm_is_allocated_page(physical_address)) return false;
    return x86_paging_map_in_root(x86_paging_current_root(),
                                  virtual_address, physical_address, flags);
}
bool vmm_map_mmio(uint64_t virtual_address, uint64_t physical_address,
                  uint64_t flags)
{
    if (!initialized || !dynamic_virtual_address(virtual_address)) return false;
    if ((physical_address & PAGE_MASK) != 0u) return false;
    return x86_paging_map_mmio_in_root(x86_paging_current_root(),
                                       virtual_address, physical_address,
                                       flags);
}
bool vmm_unmap_page(uint64_t virtual_address, uint64_t *physical_address)
{
    if (!initialized || !dynamic_virtual_address(virtual_address)) return false;
    return x86_paging_unmap_in_root(x86_paging_current_root(),
                                    virtual_address, physical_address);
}
bool vmm_translate(uint64_t virtual_address, uint64_t *physical_address, uint64_t *flags)
{
    if (!initialized) return false;
    return x86_paging_translate_in_root(x86_paging_current_root(),
                                        virtual_address, physical_address, flags);
}

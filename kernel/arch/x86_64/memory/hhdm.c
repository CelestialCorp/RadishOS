#include "hhdm.h"
#include "boot/boot_info.h"
#include "boot/memory_map.h"
static uint64_t offset;
static bool initialized;
static bool canonical(uint64_t value)
{
    uint64_t upper = value >> 48;
    return ((value >> 47) & 1u) != 0 ? upper == 0xffffu : upper == 0u;
}
bool x86_hhdm_init(void)
{
    const boot_info_t *info = boot_info_get();
    if (info == 0 || info->hhdm_offset == 0 ||
        !canonical(info->hhdm_offset) ||
        info->hhdm_offset < 0xffff800000000000ull)
        return false;
    offset = info->hhdm_offset;
    initialized = true;
    return true;
}
bool x86_hhdm_is_initialized(void) { return initialized; }
void *x86_hhdm_phys_to_virt(uint64_t physical_address)
{
    if (!initialized || physical_address > UINT64_MAX - offset) return 0;
    uint64_t address = offset + physical_address;
    if (!canonical(address)) return 0;
    return (void *)(uintptr_t)address;
}
bool x86_hhdm_virt_to_phys(const void *virtual_address, uint64_t *physical_address)
{
    if (!initialized || virtual_address == 0 || physical_address == 0) return false;
    uint64_t address = (uint64_t)(uintptr_t)virtual_address;
    if (!canonical(address) || address < offset) return false;
    uint64_t physical = address - offset;
    bool covered = false;
    for (size_t i = 0; i < memory_map_count(); ++i) {
        const memory_region_t *region = memory_map_get(i);
        if (region == 0 || region->base > UINT64_MAX - region->length) continue;
        if (physical >= region->base && physical < region->base + region->length) {
            covered = true;
            break;
        }
    }
    if (!covered) return false;
    *physical_address = physical;
    return true;
}
uint64_t x86_hhdm_offset(void) { return initialized ? offset : 0; }

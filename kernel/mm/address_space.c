#include "address_space.h"
#include "arch/x86_64/memory/hhdm.h"
#include "arch/x86_64/memory/paging.h"
#include "arch/x86_64/memory/tlb.h"
#include "pmm.h"
#define PTE_SOFTWARE_OWNED (1ull << 9)
static bool address_space_root_valid(const address_space_t *space)
{
    uint64_t physical = 0;
    if (space == 0 || !space->valid || space->root_virtual == 0 ||
        space->root_physical == 0 || (space->root_physical & 0xfffull) != 0 ||
        ((uintptr_t)space->root_virtual & 0xfffull) != 0 ||
        !x86_hhdm_virt_to_phys(space->root_virtual, &physical) ||
        physical != space->root_physical ||
        x86_hhdm_phys_to_virt(space->root_physical) != space->root_virtual)
        return false;
    return x86_paging_root_is_valid(space->root_physical);
}
static bool free_table_children(uint64_t physical, unsigned int level)
{
    volatile uint64_t *table = (volatile uint64_t *)x86_hhdm_phys_to_virt(physical);
    if (table == 0) return false;
    for (uint32_t i = 0; i < 512u; ++i) {
        uint64_t entry = table[i];
        if ((entry & X86_PAGE_PRESENT) == 0) continue;
        if (level > 1u && (entry & X86_PAGE_LARGE) == 0 &&
            (entry & PTE_SOFTWARE_OWNED) != 0) {
            uint64_t child = entry & X86_PAGE_ADDRESS_MASK;
            if (!pmm_is_allocated_page(child) ||
                !free_table_children(child, level - 1u) ||
                !pmm_free_page(child)) return false;
        }
        table[i] = 0;
    }
    return true;
}
bool address_space_create(address_space_t *space)
{
    uint64_t current_physical = x86_paging_current_root_phys();
    uint64_t *current = x86_paging_current_root();
    if (space == 0 || !pmm_is_initialized() || current == 0 ||
        !x86_paging_root_is_valid(current_physical))
        return false;
    space->valid = false;
    uint64_t physical = pmm_alloc_page();
    if (physical == 0) return false;
    uint64_t *root = (uint64_t *)x86_hhdm_phys_to_virt(physical);
    if (root == 0) { (void)pmm_free_page(physical); return false; }
    for (uint32_t i = 0; i < 256u; ++i) root[i] = 0;
    for (uint32_t i = 256u; i < 512u; ++i) root[i] = current[i];
    space->root_physical = physical;
    space->root_virtual = root;
    space->valid = true;
    return true;
}
bool address_space_destroy(address_space_t *space)
{
    if (!address_space_root_valid(space) ||
        space->root_physical == x86_paging_current_root_phys() ||
        !pmm_is_allocated_page(space->root_physical)) return false;
    volatile uint64_t *root = (volatile uint64_t *)space->root_virtual;
    for (uint32_t i = 0; i < 256u; ++i) {
        uint64_t entry = root[i];
        if ((entry & X86_PAGE_PRESENT) == 0) continue;
        if ((entry & X86_PAGE_LARGE) == 0 &&
            (entry & PTE_SOFTWARE_OWNED) != 0) {
            uint64_t child = entry & X86_PAGE_ADDRESS_MASK;
            if (!pmm_is_allocated_page(child) ||
                !free_table_children(child, 3u) ||
                !pmm_free_page(child)) return false;
        }
        root[i] = 0;
    }
    if (!pmm_free_page(space->root_physical)) return false;
    space->root_physical = 0;
    space->root_virtual = 0;
    space->valid = false;
    return true;
}
bool address_space_switch(const address_space_t *space)
{
    if (!address_space_root_valid(space)) return false;
    __asm__ volatile ("mov %0,%%cr3" : : "r"(space->root_physical) : "memory");
    x86_tlb_flush_all();
    return true;
}
#define USER_HALF_LIMIT UINT64_C(0x0000800000000000)
bool address_space_map_user_page(address_space_t *space, uint64_t virtual_address,
                                 uint64_t physical_address, uint64_t flags)
{
    if (!address_space_root_valid(space) ||
        virtual_address >= USER_HALF_LIMIT ||
        (virtual_address & 0xfffull) != 0u ||
        (flags & X86_PAGE_USER) == 0)
        return false;
    return x86_paging_map_in_root(space->root_virtual, virtual_address,
                                  physical_address, flags);
}
bool address_space_unmap_user_page(address_space_t *space, uint64_t virtual_address,
                                   uint64_t *physical_address)
{
    if (!address_space_root_valid(space) ||
        virtual_address >= USER_HALF_LIMIT ||
        (virtual_address & 0xfffull) != 0u)
        return false;
    return x86_paging_unmap_in_root(space->root_virtual, virtual_address,
                                    physical_address);
}
bool address_space_translate(const address_space_t *space, uint64_t virtual_address,
                             uint64_t *physical_address, uint64_t *flags)
{
    if (!address_space_root_valid(space)) return false;
    return x86_paging_translate_in_root(space->root_virtual, virtual_address,
                                        physical_address, flags);
}

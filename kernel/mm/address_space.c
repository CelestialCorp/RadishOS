#include "address_space.h"
#include "arch/x86_64/memory/hhdm.h"
#include "arch/x86_64/memory/paging.h"
#include "arch/x86_64/memory/tlb.h"
#include "pmm.h"
static bool free_table_children(uint64_t physical, unsigned int level)
{
    volatile uint64_t *table = (volatile uint64_t *)x86_hhdm_phys_to_virt(physical);
    if (table == 0) return false;
    for (uint32_t i = 0; i < 512u; ++i) {
        uint64_t entry = table[i];
        if ((entry & X86_PAGE_PRESENT) == 0) continue;
        if (level > 1u && (entry & X86_PAGE_LARGE) == 0) {
            uint64_t child = entry & X86_PAGE_ADDRESS_MASK;
            if (!free_table_children(child, level - 1u)) return false;
            if (!pmm_free_page(child)) return false;
        }
        table[i] = 0;
    }
    return true;
}
bool address_space_create(address_space_t *space)
{
    if (space == 0 || !pmm_is_initialized() || x86_paging_current_root() == 0)
        return false;
    space->valid = false;
    uint64_t physical = pmm_alloc_page();
    if (physical == 0) return false;
    uint64_t *root = (uint64_t *)x86_hhdm_phys_to_virt(physical);
    if (root == 0) { (void)pmm_free_page(physical); return false; }
    uint64_t *current = x86_paging_current_root();
    for (uint32_t i = 0; i < 256u; ++i) root[i] = 0;
    for (uint32_t i = 256u; i < 512u; ++i) root[i] = current[i];
    space->root_physical = physical;
    space->root_virtual = root;
    space->valid = true;
    return true;
}
bool address_space_destroy(address_space_t *space)
{
    if (space == 0 || !space->valid ||
        space->root_physical == x86_paging_current_root_phys()) return false;
    volatile uint64_t *root = (volatile uint64_t *)space->root_virtual;
    for (uint32_t i = 0; i < 256u; ++i) {
        uint64_t entry = root[i];
        if ((entry & X86_PAGE_PRESENT) == 0) continue;
        if ((entry & X86_PAGE_LARGE) == 0) {
            uint64_t child = entry & X86_PAGE_ADDRESS_MASK;
            if (!free_table_children(child, 3u)) return false;
            if (!pmm_free_page(child)) return false;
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
    if (space == 0 || !space->valid || space->root_physical == 0 ||
        (space->root_physical & 0xfffull) != 0) return false;
    __asm__ volatile ("mov %0,%%cr3" : : "r"(space->root_physical) : "memory");
    x86_tlb_flush_all();
    return true;
}

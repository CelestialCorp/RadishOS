#include "paging.h"
#include "hhdm.h"
#include "tlb.h"
#include "mm/pmm.h"
#include "arch/x86_64/cpu/msr.h"
#include "arch/x86_64/cpu/cpu.h"
#include <kernel/limits.h>
static bool initialized;
#define PTE_SOFTWARE_OWNED (1ull << 9)
/* M5 policy: X86_PAGE_USER mappings are only legal in the canonical
 * user half (below 0x0000800000000000). Combined with the existing
 * rule that only the boot root may hold kernel-half mappings, ring 3
 * can never obtain a mapping into the kernel half. */
#define USER_HALF_LIMIT UINT64_C(0x0000800000000000)
static bool nx_available;
static uint64_t boot_root_physical;
static bool canonical(uint64_t value)
{
    uint64_t upper = value >> 48;
    return ((value >> 47) & 1u) != 0 ? upper == 0xffffu : upper == 0u;
}
static volatile uint64_t *table_from_phys(uint64_t physical)
{
    return (volatile uint64_t *)x86_hhdm_phys_to_virt(physical);
}
static bool table_empty(volatile uint64_t *table)
{
    for (uint32_t i = 0; i < 512u; ++i)
        if ((table[i] & X86_PAGE_PRESENT) != 0) return false;
    return true;
}
static void rollback_empty_owned_tables(volatile uint64_t **tables,
                                           const uint64_t *table_phys,
                                           const uint32_t *indices,
                                           int max_child_level)
{
    for (int level = max_child_level; level >= 1; --level) {
        uint64_t parent_entry = tables[level - 1][indices[level - 1]];
        if ((parent_entry & PTE_SOFTWARE_OWNED) == 0 ||
            !table_empty(tables[level])) break;
        tables[level - 1][indices[level - 1]] = 0;
        (void)pmm_free_page(table_phys[level]);
    }
}
static bool create_child(volatile uint64_t *parent, uint32_t index,
                         volatile uint64_t **child, uint64_t *child_phys,
                         bool user_accessible)
{
    uint64_t entry = parent[index];
    if ((entry & X86_PAGE_PRESENT) != 0) {
        if ((entry & X86_PAGE_LARGE) != 0) return false;
        /* M5: every level walked for a user mapping must carry the
         * U/S bit, otherwise ring 3 would fault on a valid leaf. */
        if (user_accessible && (entry & X86_PAGE_USER) == 0)
            parent[index] = entry | X86_PAGE_USER;
        *child_phys = entry & X86_PAGE_ADDRESS_MASK;
        *child = table_from_phys(*child_phys);
        return *child != 0;
    }
    uint64_t physical = pmm_alloc_page();
    if (physical == 0) return false;
    volatile uint64_t *table = table_from_phys(physical);
    if (table == 0) { (void)pmm_free_page(physical); return false; }
    for (uint32_t i = 0; i < 512u; ++i) table[i] = 0;
    parent[index] = physical | X86_PAGE_PRESENT | X86_PAGE_WRITE |
                    PTE_SOFTWARE_OWNED |
                    (user_accessible ? X86_PAGE_USER : 0u);
    *child = table;
    *child_phys = physical;
    return true;
}
bool x86_paging_init(void)
{
    uint64_t cr0, cr3, cr4;
    __asm__ volatile ("mov %%cr0,%0" : "=r"(cr0));
    __asm__ volatile ("mov %%cr3,%0" : "=r"(cr3));
    __asm__ volatile ("mov %%cr4,%0" : "=r"(cr4));
    if ((cr0 & (1ull << 31)) == 0 || (cr4 & (1ull << 5)) == 0 ||
        table_from_phys(cr3 & X86_PAGE_ADDRESS_MASK) == 0)
        return false;
    const x86_cpu_info_t *cpu = x86_cpu_get_info();
    nx_available = false;
    if (cpu != 0 && cpu->features.nx && cpu->features.msr) {
        uint64_t efer = 0;
        if (x86_rdmsr(0xc0000080u, &efer)) {
            if ((efer & (1ull << 11)) == 0)
                (void)x86_wrmsr(0xc0000080u, efer | (1ull << 11));
            uint64_t verify = 0;
            nx_available = x86_rdmsr(0xc0000080u, &verify) &&
                           (verify & (1ull << 11)) != 0;
        }
    }
    boot_root_physical = cr3 & X86_PAGE_ADDRESS_MASK;
    initialized = true;
    return true;
}
bool x86_paging_root_is_valid(uint64_t physical)
{
    if (!initialized || (physical & 0xfffull) != 0 ||
        (physical & ~X86_PAGE_ADDRESS_MASK) != 0)
        return false;
    return physical == boot_root_physical || pmm_is_allocated_page(physical);
}
uint64_t x86_paging_current_root_phys(void)
{
    uint64_t cr3 = 0;
    __asm__ volatile ("mov %%cr3,%0" : "=r"(cr3));
    return cr3 & X86_PAGE_ADDRESS_MASK;
}
uint64_t *x86_paging_current_root(void)
{
    return (uint64_t *)table_from_phys(x86_paging_current_root_phys());
}
bool x86_paging_nx_supported(void) { return initialized && nx_available; }
bool x86_paging_switch_to_kernel(void)
{
    if (!initialized || boot_root_physical == 0) return false;
    __asm__ volatile ("mov %0,%%cr3" : : "r"(boot_root_physical) : "memory");
    x86_tlb_flush_all();
    return true;
}
static bool map_in_root(uint64_t *root, uint64_t virtual_address,
                        uint64_t physical_address, uint64_t flags,
                        bool require_pmm_page)
{
    const uint64_t allowed = X86_PAGE_WRITE | X86_PAGE_USER |
        X86_PAGE_WRITE_THROUGH | X86_PAGE_CACHE_DISABLE |
        X86_PAGE_NO_EXECUTE;
    if (!initialized || !canonical(virtual_address) ||
        (virtual_address & 0xfffull) != 0 ||
        (physical_address & 0xfffull) != 0 ||
        (physical_address & ~X86_PAGE_ADDRESS_MASK) != 0 ||
        (require_pmm_page && !pmm_is_allocated_page(physical_address)) ||
        (flags & ~allowed) != 0 ||
        ((flags & X86_PAGE_USER) != 0 && virtual_address >= USER_HALF_LIMIT) ||
        ((flags & X86_PAGE_NO_EXECUTE) != 0 && !nx_available))
        return false;
    uint64_t root_physical = 0;
    if (root == 0 ||
        !x86_hhdm_virt_to_phys(root, &root_physical) ||
        !x86_paging_root_is_valid(root_physical) ||
        (root_physical != boot_root_physical &&
         virtual_address >= 0xffff800000000000ull))
        return false;
    volatile uint64_t *tables[4];
    uint64_t table_phys[4] = {0, 0, 0, 0};
    uint32_t indices[4] = {
        (uint32_t)((virtual_address >> 39) & 0x1ffu),
        (uint32_t)((virtual_address >> 30) & 0x1ffu),
        (uint32_t)((virtual_address >> 21) & 0x1ffu),
        (uint32_t)((virtual_address >> 12) & 0x1ffu)
    };
    tables[0] = (volatile uint64_t *)root;
    bool user_mapping = (flags & X86_PAGE_USER) != 0;
    for (uint32_t level = 0; level < 3u; ++level) {
        if (!create_child(tables[level], indices[level],
                          &tables[level + 1u], &table_phys[level + 1u],
                          user_mapping)) {
            rollback_empty_owned_tables(tables, table_phys, indices, (int)level);
            return false;
        }
    }
    if ((tables[3][indices[3]] & X86_PAGE_PRESENT) != 0) {
        rollback_empty_owned_tables(tables, table_phys, indices, 3);
        return false;
    }
    tables[3][indices[3]] = physical_address | X86_PAGE_PRESENT | flags;
    if (root == x86_paging_current_root()) x86_tlb_invalidate_page(virtual_address);
    return true;
}
bool x86_paging_map_in_root(uint64_t *root, uint64_t virtual_address,
                            uint64_t physical_address, uint64_t flags)
{
    return map_in_root(root, virtual_address, physical_address, flags, true);
}
bool x86_paging_map_mmio_in_root(uint64_t *root, uint64_t virtual_address,
                                 uint64_t physical_address, uint64_t flags)
{
    /* MMIO frames are device-owned, never PMM pages: the caller
     * (vmm_map_mmio) validates the range and its lifetime. */
    return map_in_root(root, virtual_address, physical_address, flags, false);
}
bool x86_paging_unmap_in_root(uint64_t *root, uint64_t virtual_address,
                              uint64_t *physical_address)
{
    if (!initialized || physical_address == 0 ||
        !canonical(virtual_address) || (virtual_address & 0xfffull) != 0)
        return false;
    uint64_t root_physical = 0;
    if (root == 0 ||
        !x86_hhdm_virt_to_phys(root, &root_physical) ||
        !x86_paging_root_is_valid(root_physical) ||
        (root_physical != boot_root_physical &&
         virtual_address >= 0xffff800000000000ull))
        return false;
    volatile uint64_t *tables[4];
    uint64_t table_phys[4] = {0, 0, 0, 0};
    uint32_t indices[4] = {
        (uint32_t)((virtual_address >> 39) & 0x1ffu),
        (uint32_t)((virtual_address >> 30) & 0x1ffu),
        (uint32_t)((virtual_address >> 21) & 0x1ffu),
        (uint32_t)((virtual_address >> 12) & 0x1ffu)
    };
    tables[0] = (volatile uint64_t *)root;
    for (uint32_t level = 0; level < 3u; ++level) {
        uint64_t entry = tables[level][indices[level]];
        if ((entry & X86_PAGE_PRESENT) == 0 || (entry & X86_PAGE_LARGE) != 0)
            return false;
        table_phys[level + 1u] = entry & X86_PAGE_ADDRESS_MASK;
        tables[level + 1u] = table_from_phys(table_phys[level + 1u]);
        if (tables[level + 1u] == 0) return false;
    }
    uint64_t leaf = tables[3][indices[3]];
    if ((leaf & X86_PAGE_PRESENT) == 0) return false;
    *physical_address = leaf & X86_PAGE_ADDRESS_MASK;
    tables[3][indices[3]] = 0;
    if (root == x86_paging_current_root()) x86_tlb_invalidate_page(virtual_address);
    rollback_empty_owned_tables(tables, table_phys, indices, 3);
    return true;
}
bool x86_paging_translate_in_root(uint64_t *root, uint64_t virtual_address,
                                  uint64_t *physical_address, uint64_t *flags)
{
    if (!initialized || physical_address == 0 ||
        !canonical(virtual_address)) return false;
    uint64_t root_physical = 0;
    if (root == 0 ||
        !x86_hhdm_virt_to_phys(root, &root_physical) ||
        !x86_paging_root_is_valid(root_physical))
        return false;
    volatile uint64_t *table = (volatile uint64_t *)root;
    for (int level = 4; level >= 1; --level) {
        uint32_t index = (uint32_t)((virtual_address >> (12 + 9 * (level - 1))) & 0x1ffu);
        uint64_t entry = table[index];
        if ((entry & X86_PAGE_PRESENT) == 0) return false;
        if (level == 3 && (entry & X86_PAGE_LARGE) != 0) {
            *physical_address = (entry & 0x000fffffc0000000ull) |
                                (virtual_address & 0x3fffffffull);
            if (flags != 0) *flags = entry & ~X86_PAGE_ADDRESS_MASK;
            return true;
        }
        if (level == 2 && (entry & X86_PAGE_LARGE) != 0) {
            *physical_address = (entry & 0x000fffffffe00000ull) |
                                (virtual_address & 0x1fffffull);
            if (flags != 0) *flags = entry & ~X86_PAGE_ADDRESS_MASK;
            return true;
        }
        if (level == 1) {
            *physical_address = (entry & X86_PAGE_ADDRESS_MASK) |
                                (virtual_address & 0xfffull);
            if (flags != 0) *flags = entry & ~X86_PAGE_ADDRESS_MASK;
            return true;
        }
        table = table_from_phys(entry & X86_PAGE_ADDRESS_MASK);
        if (table == 0) return false;
    }
    return false;
}

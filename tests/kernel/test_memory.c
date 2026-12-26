#include "arch/x86_64/memory/hhdm.h"
#include "arch/x86_64/memory/paging.h"
#include "mm/address_space.h"
#include "mm/heap.h"
#include "mm/pmm.h"
#include "mm/vmm.h"
#include "debug/serial.h"
#include "debug/format.h"
#include "test.h"
#include <kernel/limits.h>
#include <stdint.h>

static void zero_page(uint64_t *page)
{
    for (uint32_t i = 0; i < 512u; ++i) page[i] = 0;
}

static void require(bool condition, uint32_t code)
{
    if (!condition) {
        serial_write("RADISHOS:M3:TEST:FAIL:");
        kprint_hex(code);
        serial_write("\n");
        kernel_test_fail(code);
    }
}

void kernel_memory_test_run(void)
{
    uint64_t free_before = pmm_free_pages();
    uint64_t physical = pmm_alloc_page();
    require(physical != 0 && (physical & (KERNEL_PAGE_SIZE - 1u)) == 0, 0x31u);
    require(!pmm_free_page(physical + 1u), 0x65u);

    void *direct = x86_hhdm_phys_to_virt(physical);
    uint64_t round_trip = UINT64_MAX;
    require(direct != 0 && x86_hhdm_virt_to_phys(direct, &round_trip) &&
            round_trip == physical, 0x32u);
    require(!x86_hhdm_virt_to_phys((const void *)(uintptr_t)0xffffffff80000000ull,
                                   &round_trip), 0x4du);
    require(pmm_free_page(physical), 0x33u);
    require(!pmm_free_page(physical), 0x34u);

    uint64_t pair = pmm_alloc_contiguous(2u, 2u);
    require(pair != 0 && ((pair / KERNEL_PAGE_SIZE) & 1u) == 0, 0x35u);
    require(pmm_free_contiguous(pair, 2u), 0x36u);

    const uint64_t test_virtual = 0xffffc00000000000ull;
    physical = pmm_alloc_page();
    require(physical != 0, 0x37u);
    require(!vmm_map_page(x86_hhdm_offset() + KERNEL_PAGE_SIZE,
                          physical, X86_PAGE_WRITE), 0x38u);
    require(!vmm_map_page(test_virtual, KERNEL_PAGE_SIZE, X86_PAGE_WRITE), 0x47u);
    require(!vmm_map_page(test_virtual, physical,
                          X86_PAGE_WRITE | X86_PAGE_USER), 0x4eu);
    require(vmm_map_page(test_virtual, physical, X86_PAGE_WRITE), 0x48u);
    const uint64_t first_pattern = 0x1111222233334444ull;
    *(volatile uint64_t *)(uintptr_t)test_virtual = first_pattern;
    require(*(volatile uint64_t *)x86_hhdm_phys_to_virt(physical) == first_pattern,
            0x60u);

    uint64_t translated = 0, flags = 0;
    require(vmm_translate(test_virtual + 17u, &translated, &flags) &&
            translated == physical + 17u &&
            (flags & X86_PAGE_PRESENT) != 0, 0x49u);
    uint64_t unmapped = 0;
    require(vmm_unmap_page(test_virtual, &unmapped) && unmapped == physical, 0x4au);
    require(!vmm_translate(test_virtual, &translated, 0), 0x4bu);
    uint64_t replacement = pmm_alloc_page();
    require(replacement != 0, 0x61u);
    uint64_t *replacement_memory =
        (uint64_t *)x86_hhdm_phys_to_virt(replacement);
    require(replacement_memory != 0, 0x62u);
    const uint64_t second_pattern = 0xaaaabbbbccccddddull;
    replacement_memory[0] = second_pattern;
    require(vmm_map_page(test_virtual, replacement, X86_PAGE_WRITE), 0x63u);
    require(*(volatile uint64_t *)(uintptr_t)test_virtual == second_pattern, 0x64u);
    require(vmm_unmap_page(test_virtual, &unmapped) &&
            unmapped == replacement, 0x66u);
    require(pmm_free_page(replacement), 0x67u);
    require(pmm_free_page(physical), 0x4cu);

    address_space_t space = {0};
    require(address_space_create(&space), 0x3du);
    uint64_t *current = x86_paging_current_root();
    require(space.root_virtual != 0 &&
            space.root_virtual[256] == current[256] &&
            space.root_virtual[511] == current[511], 0x3eu);
    for (uint32_t i = 0; i < 256u; ++i)
        require(space.root_virtual[i] == 0, 0x3fu);

    address_space_t original = {
        .root_physical = x86_paging_current_root_phys(),
        .root_virtual = x86_paging_current_root(),
        .valid = true
    };
    uint64_t original_lower_entry = original.root_virtual[0];
    address_space_t forged = {
        .root_physical = 0x400000000000ull,
        .root_virtual = (uint64_t *)(uintptr_t)0xffff800040000000ull,
        .valid = true
    };
    require(!address_space_switch(&forged), 0x53u);
    require(address_space_switch(&space), 0x4fu);
    require(x86_paging_current_root_phys() == space.root_physical, 0x50u);
    require(!address_space_destroy(&space), 0x5bu);

    uint64_t secondary_frame = pmm_alloc_page();
    require(secondary_frame != 0, 0x54u);
    require(!x86_paging_map_in_root(space.root_virtual, test_virtual,
                                    secondary_frame, X86_PAGE_WRITE), 0x70u);
    require(!x86_paging_unmap_in_root(space.root_virtual, test_virtual,
                                      &unmapped), 0x71u);

    const uint64_t private_virtual = 0x0000004000000000ull;
    require(!x86_paging_map_in_root(space.root_virtual, private_virtual,
                                    secondary_frame,
                                    X86_PAGE_WRITE | X86_PAGE_GLOBAL), 0x59u);
    require(x86_paging_map_in_root(space.root_virtual, private_virtual,
                                   secondary_frame, X86_PAGE_WRITE), 0x55u);
    require(x86_paging_translate_in_root(x86_paging_current_root(),
                                        private_virtual, &translated, 0) &&
            translated == secondary_frame, 0x56u);
    *(volatile uint64_t *)(uintptr_t)private_virtual = 0x5241444953484f53ull;
    require(*(volatile uint64_t *)(uintptr_t)private_virtual ==
            0x5241444953484f53ull, 0x5du);

    uint64_t e0 = space.root_virtual[(private_virtual >> 39) & 0x1ffu];
    uint64_t *pdpt = (uint64_t *)x86_hhdm_phys_to_virt(e0 & X86_PAGE_ADDRESS_MASK);
    uint64_t e1 = pdpt[(private_virtual >> 30) & 0x1ffu];
    uint64_t *pd = (uint64_t *)x86_hhdm_phys_to_virt(e1 & X86_PAGE_ADDRESS_MASK);
    uint64_t e2 = pd[(private_virtual >> 21) & 0x1ffu];
    require((e0 & (1ull << 9)) != 0 &&
            (e1 & (1ull << 9)) != 0 &&
            (e2 & (1ull << 9)) != 0, 0x5eu);

    require(address_space_switch(&original), 0x51u);
    require(x86_paging_current_root_phys() == original.root_physical, 0x52u);
    require(original.root_virtual[0] == original_lower_entry, 0x5fu);
    require(address_space_destroy(&space), 0x40u);
    require(!space.valid, 0x41u);
    require(pmm_is_allocated_page(secondary_frame), 0x57u);
    require(pmm_free_page(secondary_frame), 0x58u);

    uint64_t large_root_phys = pmm_alloc_page();
    uint64_t large_pdpt_phys = pmm_alloc_page();
    uint64_t large_pd_phys = pmm_alloc_page();
    require(large_root_phys != 0 && large_pdpt_phys != 0 &&
            large_pd_phys != 0, 0x68u);
    uint64_t *large_root = (uint64_t *)x86_hhdm_phys_to_virt(large_root_phys);
    uint64_t *large_pdpt = (uint64_t *)x86_hhdm_phys_to_virt(large_pdpt_phys);
    uint64_t *large_pd = (uint64_t *)x86_hhdm_phys_to_virt(large_pd_phys);
    require(large_root != 0 && large_pdpt != 0 && large_pd != 0, 0x69u);
    zero_page(large_root);
    zero_page(large_pdpt);
    zero_page(large_pd);
    const uint64_t large_virtual = 0x0000004000123456ull;
    large_root[0] = large_pdpt_phys | X86_PAGE_PRESENT | X86_PAGE_WRITE;
    large_pdpt[256] = 0x40000000ull | X86_PAGE_PRESENT |
                      X86_PAGE_WRITE | X86_PAGE_LARGE;
    require(x86_paging_translate_in_root(large_root, large_virtual,
                                         &translated, &flags) &&
            translated == 0x40123456ull &&
            (flags & X86_PAGE_LARGE) != 0, 0x6au);
    large_pdpt[256] = large_pd_phys | X86_PAGE_PRESENT | X86_PAGE_WRITE;
    large_pd[0] = 0x00800000ull | X86_PAGE_PRESENT |
                  X86_PAGE_WRITE | X86_PAGE_LARGE;
    require(x86_paging_translate_in_root(large_root, large_virtual,
                                         &translated, &flags) &&
            translated == 0x00923456ull &&
            (flags & X86_PAGE_LARGE) != 0, 0x6bu);
    require(pmm_free_page(large_pd_phys), 0x6cu);
    require(pmm_free_page(large_pdpt_phys), 0x6du);
    require(pmm_free_page(large_root_phys), 0x6eu);

    uint8_t *heap = (uint8_t *)heap_alloc(8192u);
    require(heap != 0, 0x42u);
    heap[0] = 0x5au;
    heap[8191] = 0xa5u;
    require(heap[0] == 0x5au && heap[8191] == 0xa5u, 0x43u);
    require(heap_free(heap), 0x44u);
    require(!heap_free(heap), 0x45u);

    serial_write("RADISHOS:M3:PMM:FREE_BEFORE=");
    kprint_u64(free_before);
    serial_write(" FREE_AFTER=");
    kprint_u64(pmm_free_pages());
    serial_write("\n");
    require(pmm_free_pages() == free_before, 0x46u);

    serial_write("RADISHOS:M3:PMM:PASS\n");
    serial_write("RADISHOS:M3:HHDM:PASS\n");
    serial_write("RADISHOS:M3:PAGING:PASS\n");
    serial_write("RADISHOS:M3:VMM:PASS\n");
    serial_write("RADISHOS:M3:ADDRESS_SPACE:PASS\n");
    serial_write("RADISHOS:M3:HEAP:PASS\n");
}

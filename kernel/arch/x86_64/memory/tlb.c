#include "tlb.h"
#include <kernel/limits.h>
void x86_tlb_invalidate_page(uint64_t virtual_address)
{
    __asm__ volatile ("invlpg (%0)" : : "r"((uintptr_t)virtual_address) : "memory");
}
void x86_tlb_invalidate_range(uint64_t virtual_address, uint64_t page_count)
{
    for (uint64_t i = 0; i < page_count; ++i) {
        x86_tlb_invalidate_page(virtual_address);
        if (virtual_address > UINT64_MAX - KERNEL_PAGE_SIZE) break;
        virtual_address += KERNEL_PAGE_SIZE;
    }
}
void x86_tlb_flush_all(void)
{
    uint64_t cr3;
    __asm__ volatile ("mov %%cr3,%0" : "=r"(cr3));
    __asm__ volatile ("mov %0,%%cr3" : : "r"(cr3) : "memory");
}

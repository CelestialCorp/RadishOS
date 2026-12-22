#ifndef RADISHOS_X86_64_TLB_H
#define RADISHOS_X86_64_TLB_H
#include <stdint.h>
void x86_tlb_invalidate_page(uint64_t virtual_address);
void x86_tlb_invalidate_range(uint64_t virtual_address, uint64_t page_count);
void x86_tlb_flush_all(void);
#endif

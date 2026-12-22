#include "vmm.h"
#include "arch/x86_64/memory/paging.h"
#include "arch/x86_64/memory/tlb.h"
#include "kernel/mm/pmm.h"
static bool initialized;
bool vmm_init(void)
{
    initialized = pmm_is_initialized() && x86_paging_current_root() != 0;
    return initialized;
}
bool vmm_map_page(uint64_t virtual_address, uint64_t physical_address, uint64_t flags)
{
    if (!initialized) return false;
    return x86_paging_map_in_root(x86_paging_current_root(),
                                  virtual_address, physical_address, flags);
}
bool vmm_unmap_page(uint64_t virtual_address, uint64_t *physical_address)
{
    if (!initialized) return false;
    return x86_paging_unmap_in_root(x86_paging_current_root(),
                                    virtual_address, physical_address);
}
bool vmm_translate(uint64_t virtual_address, uint64_t *physical_address, uint64_t *flags)
{
    if (!initialized) return false;
    return x86_paging_translate_in_root(x86_paging_current_root(),
                                        virtual_address, physical_address, flags);
}

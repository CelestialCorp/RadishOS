#include <radish.h>

/* M5 write-protection probe: map a read-only page (READ without
 * WRITE) and store to it. The store must fault (protection error)
 * and terminate this process with fault_detail == the mapped base
 * (a fresh process always gets RADISH_USER_MMAP_BASE as its first
 * mapping). */
int main(void)
{
    radish_mem_region_t region;
    region.address = 0;
    region.size = 4096;
    region.flags = RADISH_MEM_READ;
    region.reserved = 0;
    if (radish_mem_map(&region) != RADISH_OK) return 1;
    volatile uint64_t *page = (volatile uint64_t *)(uintptr_t)region.address;
    *page = 0x5a5a5a5a5a5a5a5aull;
    return 2; /* unreachable if write protection works */
}

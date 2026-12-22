#ifndef RADISHOS_KERNEL_MM_PMM_H
#define RADISHOS_KERNEL_MM_PMM_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
bool pmm_init(void);
bool pmm_is_initialized(void);
uint64_t pmm_alloc_page(void);
uint64_t pmm_alloc_contiguous(uint64_t page_count, uint64_t alignment_pages);
bool pmm_free_page(uint64_t physical_address);
bool pmm_is_allocated_page(uint64_t physical_address);
bool pmm_free_contiguous(uint64_t physical_address, uint64_t page_count);
uint64_t pmm_free_pages(void);
uint64_t pmm_total_pages(void);
#endif

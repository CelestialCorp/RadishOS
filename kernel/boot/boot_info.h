#ifndef RADISHOS_KERNEL_BOOT_BOOT_INFO_H
#define RADISHOS_KERNEL_BOOT_BOOT_INFO_H

#include <stdbool.h>
#include <stdint.h>
#include <kernel/error.h>
#include <kernel/limits.h>

typedef struct {
    bool valid;
    char bootloader_name[KERNEL_BOOTLOADER_NAME_MAX];
    char bootloader_version[KERNEL_BOOTLOADER_VERSION_MAX];
    uint64_t hhdm_offset;
    uint64_t paging_mode;
    uint64_t memory_region_count;
    uint64_t usable_memory_bytes;
} boot_info_t;

kernel_error_t boot_info_init(void);
const boot_info_t *boot_info_get(void);

#endif

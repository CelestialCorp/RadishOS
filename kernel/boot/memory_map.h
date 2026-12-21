#ifndef RADISHOS_KERNEL_BOOT_MEMORY_MAP_H
#define RADISHOS_KERNEL_BOOT_MEMORY_MAP_H

#include <stddef.h>
#include <stdint.h>
#include <kernel/error.h>

typedef enum {
    MEMORY_REGION_USABLE = 0,
    MEMORY_REGION_RESERVED,
    MEMORY_REGION_ACPI_RECLAIMABLE,
    MEMORY_REGION_ACPI_NVS,
    MEMORY_REGION_BAD,
    MEMORY_REGION_BOOTLOADER_RECLAIMABLE,
    MEMORY_REGION_EXECUTABLE_MODULES,
    MEMORY_REGION_FRAMEBUFFER,
    MEMORY_REGION_RESERVED_MAPPED,
    MEMORY_REGION_UNKNOWN
} memory_region_type_t;

typedef struct {
    uint64_t base;
    uint64_t length;
    memory_region_type_t type;
} memory_region_t;

kernel_error_t memory_map_init(void);
size_t memory_map_count(void);
const memory_region_t *memory_map_get(size_t index);
uint64_t memory_map_total_usable_bytes(void);

#endif

#include "memory_map.h"

#include <kernel/limits.h>
#include "limine_requests.h"
#include "debug/serial.h"

static memory_region_t regions[KERNEL_MEMORY_MAP_MAX_ENTRIES];
static size_t region_count;
static uint64_t usable_bytes;

static memory_region_type_t translate_type(uint64_t type)
{
    switch (type) {
    case 0: return MEMORY_REGION_USABLE;
    case 1: return MEMORY_REGION_RESERVED;
    case 2: return MEMORY_REGION_ACPI_RECLAIMABLE;
    case 3: return MEMORY_REGION_ACPI_NVS;
    case 4: return MEMORY_REGION_BAD;
    case 5: return MEMORY_REGION_BOOTLOADER_RECLAIMABLE;
    case 6: return MEMORY_REGION_EXECUTABLE_MODULES;
    case 7: return MEMORY_REGION_FRAMEBUFFER;
    case 8: return MEMORY_REGION_RESERVED_MAPPED;
    default: return MEMORY_REGION_UNKNOWN;
    }
}

kernel_error_t memory_map_init(void)
{
    serial_write("RADISHOS:BOOT:MEMMAP:BEGIN\n");
    struct limine_memmap_response *response = limine_memmap_request.response;
    serial_write("RADISHOS:BOOT:MEMMAP:RESPONSE_READ\n");

    if (response == 0 || response->entries == 0 || response->entry_count == 0)
        return KERNEL_ERROR_UNAVAILABLE;
    if (response->entry_count > KERNEL_MEMORY_MAP_MAX_ENTRIES)
        return KERNEL_ERROR_CAPACITY;
    serial_write("RADISHOS:BOOT:MEMMAP:COUNT_VALID\n");

    /*
     * Validate the complete source before publishing any entries. A malformed
     * response must never leave a partially visible normalized map.
     */
    uint64_t total_usable = 0;
    for (uint64_t i = 0; i < response->entry_count; ++i) {
        serial_write("RADISHOS:BOOT:MEMMAP:VALIDATE_ENTRY\n");
        const struct limine_memmap_entry *entry = response->entries[i];
        if (entry == 0 || entry->length == 0 ||
            entry->base > UINT64_MAX - entry->length)
            return KERNEL_ERROR_CORRUPT_DATA;

        if (translate_type(entry->type) == MEMORY_REGION_USABLE) {
            if (total_usable > UINT64_MAX - entry->length)
                return KERNEL_ERROR_OVERFLOW;
            total_usable += entry->length;
        }
    }

    serial_write("RADISHOS:BOOT:MEMMAP:COPY_BEGIN\n");
    for (uint64_t i = 0; i < response->entry_count; ++i) {
        const struct limine_memmap_entry *entry = response->entries[i];
        regions[i] = (memory_region_t) {
            .base = entry->base,
            .length = entry->length,
            .type = translate_type(entry->type)
        };
    }

    region_count = (size_t)response->entry_count;
    usable_bytes = total_usable;
    serial_write("RADISHOS:BOOT:MEMMAP:COPIED\n");
    return KERNEL_OK;
}

size_t memory_map_count(void)
{
    return region_count;
}

const memory_region_t *memory_map_get(size_t index)
{
    return index < region_count ? &regions[index] : 0;
}

uint64_t memory_map_total_usable_bytes(void)
{
    return usable_bytes;
}

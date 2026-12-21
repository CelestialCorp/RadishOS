#include "boot_info.h"

#include <kernel/types.h>
#include "limine_requests.h"
#include "memory_map.h"

static boot_info_t boot_info;

static void copy_string(char *destination, size_t capacity, const char *source)
{
    if (capacity == 0) return;
    size_t i = 0;
    if (source != 0) {
        while (i + 1 < capacity && source[i] != '\0') {
            destination[i] = source[i];
            ++i;
        }
    }
    destination[i] = '\0';
}

kernel_error_t boot_info_init(void)
{
    boot_info.valid = false;

    if (limine_base_revision[2] != 0)
        return KERNEL_ERROR_UNSUPPORTED;
    if (limine_hhdm_request.response == 0 ||
        limine_paging_mode_request.response == 0)
        return KERNEL_ERROR_UNAVAILABLE;
    if (limine_paging_mode_request.response->mode != 0)
        return KERNEL_ERROR_UNSUPPORTED;

    boot_info.hhdm_offset = limine_hhdm_request.response->offset;
    boot_info.paging_mode = limine_paging_mode_request.response->mode;

    struct limine_bootloader_info_response *loader =
        limine_bootloader_info_request.response;
    if (loader != 0) {
        copy_string(boot_info.bootloader_name,
                    sizeof(boot_info.bootloader_name), loader->name);
        copy_string(boot_info.bootloader_version,
                    sizeof(boot_info.bootloader_version), loader->version);
    } else {
        copy_string(boot_info.bootloader_name,
                    sizeof(boot_info.bootloader_name), "unknown");
        copy_string(boot_info.bootloader_version,
                    sizeof(boot_info.bootloader_version), "unknown");
    }

    kernel_error_t result = memory_map_init();
    if (result != KERNEL_OK)
        return result;

    boot_info.memory_region_count = memory_map_count();
    boot_info.usable_memory_bytes = memory_map_total_usable_bytes();
    boot_info.valid = true;
    return KERNEL_OK;
}

const boot_info_t *boot_info_get(void)
{
    return boot_info.valid ? &boot_info : 0;
}

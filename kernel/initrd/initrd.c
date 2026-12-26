#include "initrd.h"

#include "boot/limine_requests.h"
#include "debug/log.h"
#include "debug/format.h"
#include "debug/serial.h"
#include "proc/elf.h"
#include "proc/process.h"
#include "proc/process_manager.h"
#include "proc/scheduler.h"
#include "drivers/block/virtio_blk.h"
#include <abi/capability.h>
#include <abi/syscall.h>
#include <kernel/limits.h>
#include <shared/protocol.h>

static initrd_fs_t initrd_fs;
static bool initrd_ready = false;

bool initrd_init(void)
{
    initrd_ready = false;
    struct limine_module_response *response = limine_module_request.response;
    if (response == 0 || response->module_count == 0u ||
        response->modules == 0 || response->modules[0] == 0) {
        log_warn("RADISHOS:M5:INITRD:ABSENT");
        return false;
    }
    struct limine_file *module = response->modules[0];
    if (module->address == 0 || module->size == 0u) {
        log_error("RADISHOS:M5:INITRD:REJECT_EMPTY");
        return false;
    }

    if (module->size < RADISH_INITRD_BLOCK_SIZE * 2u ||
        module->size > RADISH_INITRD_MAX_SIZE ||
        (module->size % RADISH_INITRD_BLOCK_SIZE) != 0u) {
        log_error("RADISHOS:M5:INITRD:REJECT_SIZE");
        return false;
    }
    if (!initrd_parse(&initrd_fs, (const void *)(uintptr_t)module->address, module->size)) {
        log_error("RADISHOS:M5:INITRD:REJECT_PARSE");
        return false;
    }
    initrd_ready = true;
    log_info("RADISHOS:M5:INITRD:PARSED");
    return true;
}

bool initrd_is_ready(void)
{
    return initrd_ready;
}

const uint8_t *initrd_lookup_file(const char *path, uint64_t *size)
{
    if (!initrd_ready || path == 0) return 0;
    const initrd_entry_t *entry = initrd_lookup_regular(&initrd_fs, path);
    if (entry == 0) return 0;
    if (entry->data_offset > initrd_fs.blob_size ||
        entry->size > initrd_fs.blob_size - entry->data_offset)
        return 0;
    if (size != 0) *size = entry->size;
    return initrd_fs.blob + entry->data_offset;
}

bool initrd_boot_first_init(void)
{
    uint64_t image_size = 0;
    const uint8_t *image = initrd_lookup_file(RADISH_BOOT_INIT_ARCHIVE_NAME,
                                              &image_size);
    if (image == 0 || image_size == 0u) {
        log_error("RADISHOS:M5:INIT:NO_IMAGE");
        return false;
    }
    process_t *init = process_create_user();
    if (init == 0) return false;
    uint64_t entry = 0;
    if (!process_load_elf(init, image, (size_t)image_size, &entry)) {
        log_error("RADISHOS:M5:INIT:ELF_REJECT");
        (void)process_destroy(init);
        return false;
    }
    uint64_t stack = process_map_anonymous(
        init, RADISH_USER_STACK_TOP - RADISH_USER_STACK_SIZE,
        (uint32_t)(RADISH_USER_STACK_SIZE / KERNEL_PAGE_SIZE),
        RADISH_MEM_READ | RADISH_MEM_WRITE);
    if (stack != RADISH_USER_STACK_TOP - RADISH_USER_STACK_SIZE ||
        !process_set_image(init, entry, RADISH_USER_STACK_TOP)) {
        log_error("RADISHOS:M5:INIT:IMAGE_SETUP_FAIL");
        (void)process_destroy(init);
        return false;
    }
    /* M5f: grant only the bootstrap device capability (QUERY) before
     * the process becomes runnable; no register, IRQ or DMA rights
     * are ever granted to user space. */
    kernel_object_t *device = virtio_blk_device_object();
    if (device != 0 &&
        !process_grant_capability(init, device, RADISH_RIGHT_QUERY)) {
        log_error("RADISHOS:M5:INIT:DEVICE_GRANT_FAIL");
        (void)process_destroy(init);
        return false;
    }
    kernel_object_t *process_manager = process_manager_object();
    if (process_manager == 0 ||
        !process_grant_capability(init, process_manager,
                                  RADISH_RIGHT_SPAWN | RADISH_RIGHT_DELEGATE)) {
        log_error("RADISHOS:M6:INIT:PROCESS_MANAGER_GRANT_FAIL");
        (void)process_destroy(init);
        return false;
    }
    if (!scheduler_is_started()) {
        log_error("RADISHOS:M5:INIT:SCHEDULER_NOT_READY");
        (void)process_destroy(init);
        return false;
    }
    if (!process_start(init)) {
        log_error("RADISHOS:M5:INIT:START_FAIL");
        (void)process_destroy(init);
        return false;
    }
    serial_write("RADISHOS:M5:INIT:STARTED\n");
    return true;
}

bool initrd_boot_devmgr_init(void)
{
    uint64_t image_size = 0;
    const uint8_t *image = initrd_lookup_file("boot/devmgr", &image_size);
    if (image == 0 || image_size == 0u) {
        log_error("RADISHOS:M6:DEVMGR:NO_IMAGE");
        return false;
    }
    process_t *devmgr = process_create_user();
    if (devmgr == 0) return false;
    uint64_t entry = 0;
    if (!process_load_elf(devmgr, image, (size_t)image_size, &entry)) {
        log_error("RADISHOS:M6:DEVMGR:ELF_REJECT");
        (void)process_destroy(devmgr);
        return false;
    }
    uint64_t stack = process_map_anonymous(
        devmgr, RADISH_USER_STACK_TOP - RADISH_USER_STACK_SIZE,
        (uint32_t)(RADISH_USER_STACK_SIZE / KERNEL_PAGE_SIZE),
        RADISH_MEM_READ | RADISH_MEM_WRITE);
    if (stack != RADISH_USER_STACK_TOP - RADISH_USER_STACK_SIZE ||
        !process_set_image(devmgr, entry, RADISH_USER_STACK_TOP)) {
        log_error("RADISHOS:M6:DEVMGR:IMAGE_SETUP_FAIL");
        (void)process_destroy(devmgr);
        return false;
    }
    if (!scheduler_is_started()) {
        log_error("RADISHOS:M6:DEVMGR:SCHEDULER_NOT_READY");
        (void)process_destroy(devmgr);
        return false;
    }
    if (!process_start(devmgr)) {
        log_error("RADISHOS:M6:DEVMGR:START_FAIL");
        (void)process_destroy(devmgr);
        return false;
    }
    /* devmgr è un server long-running: non attendere l'uscita.
     * Il processo resta schedulato e il kernel continua. */
    serial_write("RADISHOS:M6:DEVMGR:STARTED\n");
    return true;
}

bool initrd_boot_vfs_init(void)
{
    uint64_t image_size = 0;
    const uint8_t *image = initrd_lookup_file("boot/vfs", &image_size);
    if (image == 0 || image_size == 0u) {
        log_error("RADISHOS:M6:VFS:NO_IMAGE");
        return false;
    }
    process_t *vfs = process_create_user();
    if (vfs == 0) return false;
    uint64_t entry = 0;
    if (!process_load_elf(vfs, image, (size_t)image_size, &entry)) {
        log_error("RADISHOS:M6:VFS:ELF_REJECT");
        (void)process_destroy(vfs);
        return false;
    }
    uint64_t stack = process_map_anonymous(
        vfs, RADISH_USER_STACK_TOP - RADISH_USER_STACK_SIZE,
        (uint32_t)(RADISH_USER_STACK_SIZE / KERNEL_PAGE_SIZE),
        RADISH_MEM_READ | RADISH_MEM_WRITE);
    if (stack != RADISH_USER_STACK_TOP - RADISH_USER_STACK_SIZE ||
        !process_set_image(vfs, entry, RADISH_USER_STACK_TOP)) {
        log_error("RADISHOS:M6:VFS:IMAGE_SETUP_FAIL");
        (void)process_destroy(vfs);
        return false;
    }
    if (!scheduler_is_started()) {
        log_error("RADISHOS:M6:VFS:SCHEDULER_NOT_READY");
        (void)process_destroy(vfs);
        return false;
    }
    if (!process_start(vfs)) {
        log_error("RADISHOS:M6:VFS:START_FAIL");
        (void)process_destroy(vfs);
        return false;
    }
    serial_write("RADISHOS:M6:VFS:STARTED\n");
    return true;
}

/* Avviare il Supervisor dal modulo initrd (percorso bootstrap M6).
 * Come devmgr, il Supervisor è un server long-running: non si attende
 * l'uscita. */
bool initrd_boot_supervisor_init(void)
{
    uint64_t image_size = 0;
    const uint8_t *image = initrd_lookup_file("boot/supervisor", &image_size);
    if (image == 0 || image_size == 0u) {
        log_error("RADISHOS:M6:SUPERVISOR:NO_IMAGE");
        return false;
    }
    process_t *supervisor = process_create_user();
    if (supervisor == 0) return false;
    uint64_t entry = 0;
    if (!process_load_elf(supervisor, image, (size_t)image_size, &entry)) {
        log_error("RADISHOS:M6:SUPERVISOR:ELF_REJECT");
        (void)process_destroy(supervisor);
        return false;
    }
    uint64_t stack = process_map_anonymous(
        supervisor, RADISH_USER_STACK_TOP - RADISH_USER_STACK_SIZE,
        (uint32_t)(RADISH_USER_STACK_SIZE / KERNEL_PAGE_SIZE),
        RADISH_MEM_READ | RADISH_MEM_WRITE);
    if (stack != RADISH_USER_STACK_TOP - RADISH_USER_STACK_SIZE ||
        !process_set_image(supervisor, entry, RADISH_USER_STACK_TOP)) {
        log_error("RADISHOS:M6:SUPERVISOR:IMAGE_SETUP_FAIL");
        (void)process_destroy(supervisor);
        return false;
    }
    if (!scheduler_is_started()) {
        log_error("RADISHOS:M6:SUPERVISOR:SCHEDULER_NOT_READY");
        (void)process_destroy(supervisor);
        return false;
    }
    if (!process_start(supervisor)) {
        log_error("RADISHOS:M6:SUPERVISOR:START_FAIL");
        (void)process_destroy(supervisor);
        return false;
    }
    serial_write("RADISHOS:M6:SUPERVISOR:STARTED\n");
    return true;
}

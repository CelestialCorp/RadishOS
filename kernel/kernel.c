#include <stdint.h>

#include "boot/boot_info.h"
#include "boot/memory_map.h"
#include "debug/format.h"
#include "debug/log.h"
#include "drivers/framebuffer/framebuffer.h"
#include "debug/serial.h"
#include "panic.h"

extern volatile uint64_t limine_base_revision[3];

static __attribute__((noreturn)) void halt_forever(void)
{
    for (;;) {
        __asm__ volatile ("cli; hlt");
    }
}

#if defined(RADISHOS_QEMU_TEST)
static __attribute__((noreturn)) void qemu_exit(uint32_t code)
{
    __asm__ volatile ("outl %0, %1" : : "a"(code), "Nd"((uint16_t)0xF4));
    halt_forever();
}
#endif

void kernel_main(void)
{
    serial_init();
    log_info("RadishOS M1 kernel entry");

    if (limine_base_revision[2] != 0) {
        log_error("Limine base revision unsupported");
#if defined(RADISHOS_QEMU_TEST)
        qemu_exit(0x12);
#else
        kernel_panic("Limine base revision unsupported");
#endif
    }

    kernel_error_t result = boot_info_init();
    if (result != KERNEL_OK) {
        log_error("Boot information validation failed");
        kprint_u64((uint64_t)(-result));
        serial_write("\n");
#if defined(RADISHOS_QEMU_TEST)
        qemu_exit(0x12);
#else
        kernel_panic("invalid boot information");
#endif
    }

    const boot_info_t *info = boot_info_get();
    if (info == 0) {
#if defined(RADISHOS_QEMU_TEST)
        qemu_exit(0x12);
#else
        kernel_panic("boot information unavailable");
#endif
    }

    serial_write("[INFO] Bootloader: ");
    serial_write(info->bootloader_name);
    serial_write(" ");
    serial_write(info->bootloader_version);
    serial_write("\n[INFO] Memory regions: ");
    kprint_u64(info->memory_region_count);
    serial_write("\n[INFO] Usable memory bytes: ");
    kprint_u64(info->usable_memory_bytes);
    serial_write("\n[INFO] HHDM offset: ");
    kprint_hex(info->hhdm_offset);
    serial_write("\n[INFO] Paging mode: ");
    kprint_u64(info->paging_mode);
    serial_write("\n");

    framebuffer_info_t framebuffer;
    if (framebuffer_init(&framebuffer)) {
        serial_write("[INFO] Framebuffer: ");
        kprint_u64(framebuffer.width);
        serial_write("x");
        kprint_u64(framebuffer.height);
        serial_write("x");
        kprint_u64(framebuffer.bpp);
        serial_write("\n");
    } else {
        log_info("No usable framebuffer response; serial remains primary");
    }

    if (memory_map_count() == 0 || memory_map_get(0) == 0) {
#if defined(RADISHOS_QEMU_TEST)
        qemu_exit(0x12);
#else
        kernel_panic("memory map empty");
#endif
    }

#if defined(RADISHOS_TEST_FORCE_FAILURE)
    serial_write("RADISHOS:BOOT:FAIL:INJECTED\n");
    qemu_exit(0x11);
#elif defined(RADISHOS_QEMU_TEST)
    serial_write("RADISHOS:BOOT:PASS\n");
    qemu_exit(0x10);
#else
    serial_write("RADISHOS:BOOT:READY\n");
    halt_forever();
#endif
}

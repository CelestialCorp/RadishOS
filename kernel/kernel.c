#include <stdint.h>

#include "debug/serial.h"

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
    serial_write("RADISHOS:BOOT:START\n");

    if (limine_base_revision[2] != 0) {
        serial_write("RADISHOS:BOOT:FAIL:LIMINE_BASE_REVISION_UNSUPPORTED\n");
#if defined(RADISHOS_QEMU_TEST)
        qemu_exit(0x12);
#else
        halt_forever();
#endif
    }

    serial_write("RADISHOS:BOOT:LIMINE_BASE_REVISION_6:OK\n");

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

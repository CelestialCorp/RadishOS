#include <stdint.h>

#include "test.h"

static KTEST_NORETURN void halt_forever(void)
{
    for (;;) {
        __asm__ volatile ("cli; hlt");
    }
}

KTEST_NORETURN void kernel_test_exit(uint32_t code)
{
    __asm__ volatile ("outl %0, %1" : : "a"(code), "Nd"((uint16_t)0xF4));
    halt_forever();
}

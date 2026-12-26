#include <stdint.h>

#include "test.h"

KTEST_NORETURN void kernel_test_pass(void)
{
    kernel_test_serial_pass();
    kernel_test_exit(0x10);
}

KTEST_NORETURN void kernel_test_fail_injected(void)
{
    kernel_test_serial_fail_injected();
    kernel_test_exit(0x11);
}

KTEST_NORETURN void kernel_test_fail(uint32_t code)
{
    kernel_test_serial_fail();
    kernel_test_exit(code);
}

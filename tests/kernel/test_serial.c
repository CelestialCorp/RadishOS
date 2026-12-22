#include "debug/serial.h"
#include "test.h"

void kernel_test_serial_pass(void)
{
    serial_write("RADISHOS:BOOT:PASS\n");
}

void kernel_test_serial_fail_injected(void)
{
    serial_write("RADISHOS:BOOT:FAIL:INJECTED\n");
}

void kernel_test_serial_fail(void)
{
    serial_write("RADISHOS:BOOT:FAIL:INTERNAL\n");
}

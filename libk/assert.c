#include "assert.h"

#include "kernel/panic.h"
#include "kernel/debug/log.h"
#include "kernel/debug/serial.h"

__attribute__((noreturn)) void kassert_fail(const char *expression,
                                             const char *file,
                                             unsigned int line)
{
    log_error("ASSERTION FAILED");
    serial_write(expression);
    serial_write(" at ");
    serial_write(file);
    serial_write(":");
    char digits[11];
    unsigned int n = line, i = 0;
    do { digits[i++] = (char)('0' + n % 10); n /= 10; } while (n && i < sizeof(digits));
    while (i) {
        char c[2] = { digits[--i], '\0' };
        serial_write(c);
    }
    serial_write("\n");
    kernel_panic("assertion failure");
}

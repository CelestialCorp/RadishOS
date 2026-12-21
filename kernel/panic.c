#include "panic.h"

#include "debug/log.h"

__attribute__((noreturn)) void kernel_panic(const char *reason)
{
    log_error("PANIC");
    log_write(reason != 0 ? reason : "unspecified");
    log_write("\n");
    for (;;) {
        __asm__ volatile ("cli; hlt");
    }
}

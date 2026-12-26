#ifndef RADISHOS_KERNEL_PANIC_H
#define RADISHOS_KERNEL_PANIC_H

__attribute__((noreturn)) void kernel_panic(const char *reason);

#endif

#ifndef RADISHOS_KERNEL_PROC_CONTEXT_H
#define RADISHOS_KERNEL_PROC_CONTEXT_H
#include <stdint.h>
void context_switch(uintptr_t **old_stack, uintptr_t *new_stack);
#endif

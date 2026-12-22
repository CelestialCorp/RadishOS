#ifndef RADISHOS_KERNEL_MM_PAGE_FAULT_H
#define RADISHOS_KERNEL_MM_PAGE_FAULT_H
#include "arch/x86_64/cpu/interrupts.h"
__attribute__((noreturn)) void page_fault_handle(const x86_interrupt_frame_t *frame);
#endif

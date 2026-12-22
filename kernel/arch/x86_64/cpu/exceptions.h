#ifndef RADISHOS_X86_64_EXCEPTIONS_H
#define RADISHOS_X86_64_EXCEPTIONS_H
#include <stdbool.h>
#include "interrupts.h"
void x86_exception_dispatch(x86_interrupt_frame_t *frame);
void x86_exception_test_arm(void);
bool x86_exception_test_seen(void);
void x86_exception_ud2_test_arm(void);
bool x86_exception_ud2_test_seen(void);
#endif

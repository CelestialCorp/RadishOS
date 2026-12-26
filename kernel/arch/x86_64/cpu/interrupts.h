#ifndef RADISHOS_X86_64_INTERRUPTS_H
#define RADISHOS_X86_64_INTERRUPTS_H
#include <stdint.h>
typedef struct {
    uint64_t r15,r14,r13,r12,r11,r10,r9,r8;
    uint64_t rsi,rdi,rbp,rdx,rcx,rbx,rax;
    uint64_t vector,error_code,rip,cs,rflags,rsp,ss;
} x86_interrupt_frame_t;
void x86_interrupts_init(void);
/* Returns the syscall result for vector0x80 (M5); other vectors
 * return0. The interrupt stubs ignore the value. */
int64_t x86_interrupt_dispatch(x86_interrupt_frame_t *frame);
uintptr_t x86_interrupt_stub_address(unsigned int vector);
#endif

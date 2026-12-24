#include "interrupts.h"
#include "exceptions.h"
#include "idt.h"
#include "panic.h"
#include "../interrupt/timer.h"
#include "syscall.h"
void x86_interrupts_init(void) { x86_idt_init(); }
int64_t x86_interrupt_dispatch(x86_interrupt_frame_t *frame)
{
    if (frame==0) kernel_panic("null interrupt frame");
    if (frame->vector<32u) { x86_exception_dispatch(frame); return 0; }
    if (frame->vector==64u) { x86_timer_interrupt_handler(); return 0; }
    if (frame->vector==X86_SYSCALL_VECTOR) return x86_syscall_dispatch(frame);
    if (frame->vector==255u) return 0;
    kernel_panic("unexpected external interrupt");
}
uintptr_t x86_interrupt_stub_address(unsigned int vector)
{
    extern void x86_isr_0(void); extern void x86_isr_1(void);
    extern void x86_isr_2(void); extern void x86_isr_3(void);
    extern void x86_isr_4(void); extern void x86_isr_5(void);
    extern void x86_isr_6(void); extern void x86_isr_7(void);
    extern void x86_isr_8(void); extern void x86_isr_9(void);
    extern void x86_isr_10(void); extern void x86_isr_11(void);
    extern void x86_isr_12(void); extern void x86_isr_13(void);
    extern void x86_isr_14(void); extern void x86_isr_15(void);
    extern void x86_isr_16(void); extern void x86_isr_17(void);
    extern void x86_isr_18(void); extern void x86_isr_19(void);
    extern void x86_isr_20(void); extern void x86_isr_21(void);
    extern void x86_isr_22(void); extern void x86_isr_23(void);
    extern void x86_isr_24(void); extern void x86_isr_25(void);
    extern void x86_isr_26(void); extern void x86_isr_27(void);
    extern void x86_isr_28(void); extern void x86_isr_29(void);
    extern void x86_isr_30(void); extern void x86_isr_31(void);
    extern void x86_isr_32(void); extern void x86_isr_33(void);
    extern void x86_isr_34(void); extern void x86_isr_35(void);
    extern void x86_isr_36(void); extern void x86_isr_37(void);
    extern void x86_isr_38(void); extern void x86_isr_39(void);
    extern void x86_isr_40(void); extern void x86_isr_41(void);
    extern void x86_isr_42(void); extern void x86_isr_43(void);
    extern void x86_isr_44(void); extern void x86_isr_45(void);
    extern void x86_isr_46(void); extern void x86_isr_47(void);
    extern void x86_isr_64(void); extern void x86_isr_255(void);
    static void (*const stubs[48])(void) = {
        x86_isr_0,x86_isr_1,x86_isr_2,x86_isr_3,x86_isr_4,x86_isr_5,
        x86_isr_6,x86_isr_7,x86_isr_8,x86_isr_9,x86_isr_10,x86_isr_11,
        x86_isr_12,x86_isr_13,x86_isr_14,x86_isr_15,x86_isr_16,x86_isr_17,
        x86_isr_18,x86_isr_19,x86_isr_20,x86_isr_21,x86_isr_22,x86_isr_23,
        x86_isr_24,x86_isr_25,x86_isr_26,x86_isr_27,x86_isr_28,x86_isr_29,
        x86_isr_30,x86_isr_31,x86_isr_32,x86_isr_33,x86_isr_34,x86_isr_35,
        x86_isr_36,x86_isr_37,x86_isr_38,x86_isr_39,x86_isr_40,x86_isr_41,
        x86_isr_42,x86_isr_43,x86_isr_44,x86_isr_45,x86_isr_46,x86_isr_47
    };
    if (vector<48u) return (uintptr_t)stubs[vector];
    return vector==64u ? (uintptr_t)x86_isr_64 : (uintptr_t)x86_isr_255;
}

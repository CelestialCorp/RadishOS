#include "exceptions.h"
#include "debug/log.h"
#include "debug/format.h"
#include "panic.h"
#include "mm/page_fault.h"
#include "proc/process.h"
static volatile bool breakpoint_armed;
static volatile bool breakpoint_seen;
static volatile bool ud2_armed;
static volatile bool ud2_seen;
void x86_exception_test_arm(void)
{
    breakpoint_armed=true;
    breakpoint_seen=false;
}
bool x86_exception_test_seen(void) { return breakpoint_seen; }
void x86_exception_ud2_test_arm(void)
{
    ud2_armed=true;
    ud2_seen=false;
}
bool x86_exception_ud2_test_seen(void) { return ud2_seen; }
void x86_exception_dispatch(x86_interrupt_frame_t *frame)
{
    if (frame==0) kernel_panic("null exception frame");
    if (frame->vector == 14u) page_fault_handle(frame);
    /* M5: any other exception raised in ring 3 terminates the
     * offending process — it never returns to the faulting context
     * and never reaches the kernel FATAL path. */
    if ((frame->cs & 3u) != 0u) {
        log_error("RADISHOS:M5:USER_FAULT:KILL vector=");
        kprint_u64(frame->vector);
        log_write(" rip=");
        kprint_hex(frame->rip);
        log_write(" error=");
        kprint_hex(frame->error_code);
        log_write("\n");
        process_kill_current(PROCESS_REASON_FAULT, frame->vector);
    }
    if (frame->vector==3u && breakpoint_armed && frame->error_code==0u &&
        frame->rip!=0u && (frame->cs&3u)==0u) {
        breakpoint_seen=true;
        breakpoint_armed=false;
        log_info("M2 T5 breakpoint exception handled");
        return;
    }
    if (frame->vector==6u && ud2_armed && frame->error_code==0u &&
        frame->rip!=0u && (frame->cs&3u)==0u) {
        frame->rip+=2u;
        ud2_seen=true;
        ud2_armed=false;
        log_info("M2 controlled invalid-opcode exception handled");
        return;
    }
    log_error("RADISHOS:M2:EXCEPTION:FATAL");
    log_error("Unhandled CPU exception vector");
    kprint_u64(frame->vector);
    log_write(" error="); kprint_hex(frame->error_code);
    log_write(" rip="); kprint_hex(frame->rip); log_write("\n");
    kernel_panic("unhandled CPU exception");
}

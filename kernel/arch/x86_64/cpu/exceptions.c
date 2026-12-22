#include "exceptions.h"
#include "debug/log.h"
#include "debug/format.h"
#include "panic.h"
static volatile bool test_armed;
static volatile bool breakpoint_seen;
void x86_exception_test_arm(void) { test_armed=true; breakpoint_seen=false; }
bool x86_exception_test_seen(void) { return breakpoint_seen; }
void x86_exception_dispatch(x86_interrupt_frame_t *frame)
{
    if (frame==0) kernel_panic("null exception frame");
    if (frame->vector==3u && test_armed) {
        breakpoint_seen=true;
        test_armed=false;
        log_info("M2 T5 breakpoint exception handled");
        return;
    }
    log_error("Unhandled CPU exception vector");
    kprint_u64(frame->vector);
    log_write(" error="); kprint_hex(frame->error_code);
    log_write(" rip="); kprint_hex(frame->rip); log_write("\n");
    kernel_panic("unhandled CPU exception");
}

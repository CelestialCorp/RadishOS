#include "page_fault.h"
#include "debug/log.h"
#include "debug/format.h"
#include "panic.h"
#include "proc/process.h"
static uint64_t read_cr2(void)
{
    uint64_t address;
    __asm__ volatile ("mov %%cr2,%0" : "=r"(address));
    return address;
}
__attribute__((noreturn)) void page_fault_handle(const x86_interrupt_frame_t *frame)
{
    if (frame == 0) kernel_panic("page fault without interrupt frame");
    uint64_t address = read_cr2();
    /* M5: a page fault raised in ring 3 terminates the process. The
     * M3 FATAL marker below is reserved for kernel-mode faults and is
     * part of the negative-test contract. */
    if ((frame->cs & 3u) != 0u) {
        log_error("RADISHOS:M5:USER_FAULT:KILL pf_address=");
        kprint_hex(address);
        log_write(" rip=");
        kprint_hex(frame->rip);
        log_write("\n");
        process_kill_current(PROCESS_REASON_FAULT, address);
    }
    log_error("RADISHOS:M3:PAGE_FAULT:FATAL");
    log_error("Page fault address=");
    kprint_hex(address);
    log_write(" error=");
    kprint_hex(frame->error_code);
    log_write(" rip=");
    kprint_hex(frame->rip);
    log_write("\n");
    kernel_panic("unhandled page fault");
}

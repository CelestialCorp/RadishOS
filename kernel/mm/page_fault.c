#include "page_fault.h"
#include "debug/log.h"
#include "debug/format.h"
#include "panic.h"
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

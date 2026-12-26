#include "syscall.h"
#include "gdt.h"
#include "msr.h"
#include "proc/process.h"
#include "panic.h"

/* Single-CPU scratch shared with syscall_entry.S. The kernel stack
 * slot is republished by the scheduler on every context switch; the
 * user RSP slot only lives between entry and frame construction. */
uint64_t x86_syscall_kernel_stack;
uint64_t x86_syscall_user_rsp_save;

extern void x86_syscall_entry(void);

#define USER_HALF_LIMIT UINT64_C(0x0000800000000000)

static bool user_canonical(uint64_t value)
{
    return value != 0 && value < USER_HALF_LIMIT && (value >> 48) == 0u;
}

bool x86_syscall_init(void)
{
    uint64_t efer = 0;
    if (!x86_rdmsr(X86_MSR_EFER, &efer)) return false;
    if ((efer & X86_EFER_SCE) == 0) {
        if (!x86_wrmsr(X86_MSR_EFER, efer | X86_EFER_SCE)) return false;
    }
    /* SYSCALL: CS=0x08, SS=0x10. SYSRET: CS=STAR[63:48]+16=0x33,
     * SS=STAR[63:48]+8=0x2B (see gdt.c slot layout). */
    uint64_t star = (0x23ull << 48) | (0x08ull << 32);
    if (!x86_wrmsr(X86_MSR_STAR, star)) return false;
    if (!x86_wrmsr(X86_MSR_LSTAR, (uint64_t)(uintptr_t)x86_syscall_entry))
        return false;
    if (!x86_wrmsr(X86_MSR_FMASK, X86_SYSCALL_FMASK)) return false;
    /* Deterministic GS base: ring 3 must never observe a kernel
     * segment base. M5 is single-CPU and uses global state, so no
     * SWAPGS protocol is required. */
    (void)x86_wrmsr(0xc0000101u, 0); /* IA32_GS_BASE */
    (void)x86_wrmsr(0xc0000102u, 0); /* IA32_KERNEL_GS_BASE */
    return true;
}

void x86_syscall_set_kernel_stack(uint64_t stack_top)
{
    x86_syscall_kernel_stack = stack_top;
}

bool x86_syscall_return_check(x86_interrupt_frame_t *frame)
{
    if (frame == 0) return false;
    if (frame->cs != X86_GDT_USER_CODE || frame->ss != X86_GDT_USER_DATA)
        return false;
    if (!user_canonical(frame->rip)) return false;
    if (!user_canonical(frame->rsp)) return false;
    if ((frame->rsp & 7u) != 0u) return false;
    uint64_t rflags = frame->rflags;
    rflags |= (1ull << 1) | (1ull << 9);      /* reserved bit, IF */
    rflags &= ~((1ull << 8) |                 /* TF */
                (1ull << 10) |                /* DF (SysV ABI) */
                (3ull << 12) |                /* IOPL */
                (1ull << 14) |                /* NT */
                (1ull << 18));                /* AC */
    frame->rflags = rflags;
    return true;
}

/* Reached only when the frame cannot be safely returned to: terminate
 * the owning process, or panic when no user process owns the context
 * (a kernel bug — ring 0 must never build an unsafe SYSRET frame). */
void x86_syscall_return_bad(void) __attribute__((noreturn));
void x86_syscall_return_bad(void)
{
    process_t *process = process_current();
    if (process == 0)
        kernel_panic("unsafe syscall return outside a user process");
    process_kill_current(PROCESS_REASON_UNSAFE, 0);
}

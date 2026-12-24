#ifndef RADISHOS_X86_64_SYSCALL_H
#define RADISHOS_X86_64_SYSCALL_H

#include <stdbool.h>
#include <stdint.h>
#include "interrupts.h"

/* M5 SYSCALL/SYSRETQ boundary (ADR 0011).
 *
 * Entry (syscall_entry.S): saves the user RSP in a single-CPU scratch
 * slot, swaps to the current thread's kernel stack (published by the
 * scheduler), builds an interrupt-compatible frame and dispatches.
 * Return: validates the user RIP/RSP, sanitizes RFLAGS, then SYSRETQ.
 * Unsafe return contexts terminate the process instead of returning. */

#define X86_SYSCALL_VECTOR 0x80u
#define X86_MSR_STAR 0xc0000081u
#define X86_MSR_LSTAR 0xc0000082u
#define X86_MSR_FMASK 0xc0000084u
#define X86_MSR_EFER 0xc0000080u
#define X86_EFER_SCE (1ull << 0)
/* Masked on SYSCALL entry: TF, IF, DF, IOPL, NT, AC. */
#define X86_SYSCALL_FMASK 0x47700ull

bool x86_syscall_init(void);
void x86_syscall_set_kernel_stack(uint64_t stack_top);
/* Syscall dispatcher (kernel/sys/syscall.c): validates the frame and
 * returns the ABI result (>=0 or -RADISH_ERR_*). */
int64_t x86_syscall_dispatch(x86_interrupt_frame_t *frame);
/* Frame check used by the SYSRET path: validates user RIP/RSP/CS/SS
 * and rewrites frame->rflags with the sanitized value. */
bool x86_syscall_return_check(x86_interrupt_frame_t *frame);

#endif /* RADISHOS_X86_64_SYSCALL_H */

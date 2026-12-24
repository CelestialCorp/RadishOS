.text
.extern x86_interrupt_dispatch
.extern x86_syscall_return_check
.extern x86_syscall_return_bad
.extern x86_syscall_kernel_stack
.extern x86_syscall_user_rsp_save

/* M5 SYSCALL entry (ADR 0011).
 *
 * On entry: RAX = syscall number, RDI/RSI/RDX/R10/R8/R9 = arguments,
 * RCX = user RIP, R11 = user RFLAGS, RSP = user stack.
 *
 * Builds the exact x86_interrupt_frame_t layout (22 pushes = 176
 * bytes keeps the kernel stack 16-byte aligned for the call), so the
 * dispatcher is shared with the interrupt path. Vector0x80 routes to
 * the syscall dispatcher. Return path validates the frame and uses
 * SYSRETQ; the result stays in RAX. */
.global x86_syscall_entry
.type x86_syscall_entry,@function
x86_syscall_entry:
    movq %rsp, x86_syscall_user_rsp_save(%rip)
    movq x86_syscall_kernel_stack(%rip), %rsp
    testq %rsp, %rsp
    jz 1f
    pushq $0x2b                          /* ss: user data */
    pushq x86_syscall_user_rsp_save(%rip)/* rsp: user stack */
    pushq %r11                           /* rflags */
    pushq $0x33                          /* cs: user code */
    pushq %rcx                           /* rip */
    pushq $0                             /* error code */
    pushq $0x80                          /* vector: syscall */
    pushq %rax                           /* rax: syscall number */
    pushq %rbx
    pushq %rcx
    pushq %rdx
    pushq %rbp
    pushq %rdi
    pushq %rsi
    pushq %r8
    pushq %r9
    pushq %r10
    pushq %r11
    pushq %r12
    pushq %r13
    pushq %r14
    pushq %r15
    movq %rsp, %rdi
    call x86_interrupt_dispatch
    /* RAX holds the syscall result; park it in the frame while the
     * return path validates and sanitizes. */
    movq %rax, 112(%rsp)                 /* frame->rax */
    movq %rsp, %rdi
    call x86_syscall_return_check
    testq %rax, %rax
    jz 2f
    movq 112(%rsp), %rax                 /* result */
    movq 136(%rsp), %rcx                 /* user rip */
    movq 152(%rsp), %r11                 /* sanitized rflags */
    movq 160(%rsp), %rsp                 /* user stack */
    sysretq
1:  call x86_syscall_return_bad
2:  call x86_syscall_return_bad
    jmp 1b
.size x86_syscall_entry,.-x86_syscall_entry

/* void x86_enter_user(uint64_t entry, uint64_t user_stack); */
.global x86_enter_user
.type x86_enter_user,@function
x86_enter_user:
    cli
    pushq $0x2b
    pushq %rsi
    pushq $0x202
    pushq $0x33
    pushq %rdi
    iretq
.size x86_enter_user,.-x86_enter_user

.section .note.GNU-stack,"",@progbits

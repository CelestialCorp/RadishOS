#include <stdint.h>
.text
.extern x86_interrupt_dispatch
.macro NOERR n
.global x86_isr_\n
x86_isr_\n:
    pushq $0
    pushq $\n
    jmp x86_isr_common
.endm
.macro ERR n
.global x86_isr_\n
x86_isr_\n:
    pushq $\n
    jmp x86_isr_common
.endm
NOERR 0
NOERR 1
NOERR 2
NOERR 3
NOERR 4
NOERR 5
NOERR 6
NOERR 7
ERR 8
NOERR 9
ERR 10
ERR 11
ERR 12
ERR 13
ERR 14
NOERR 15
NOERR 16
ERR 17
NOERR 18
NOERR 19
NOERR 20
ERR 21
NOERR 22
NOERR 23
NOERR 24
NOERR 25
NOERR 26
NOERR 27
NOERR 28
ERR 29
ERR 30
NOERR 31
NOERR 32
NOERR 33
NOERR 34
NOERR 35
NOERR 36
NOERR 37
NOERR 38
NOERR 39
NOERR 40
NOERR 41
NOERR 42
NOERR 43
NOERR 44
NOERR 45
NOERR 46
NOERR 47
NOERR 255
x86_isr_common:
    cld
    pushq %rax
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
    movq %rsp,%r12
    movq %rsp,%rdi
    andq $-16,%rsp
    call x86_interrupt_dispatch
    movq %r12,%rsp
    popq %r15
    popq %r14
    popq %r13
    popq %r12
    popq %r11
    popq %r10
    popq %r9
    popq %r8
    popq %rsi
    popq %rdi
    popq %rbp
    popq %rdx
    popq %rcx
    popq %rbx
    popq %rax
    addq $16,%rsp
    iretq
.global x86_gdt_load
x86_gdt_load:
    lgdt (%rdi)
    pushq $0x08
    leaq 1f(%rip),%rax
    pushq %rax
    lretq
1:
    movw $0x10,%ax
    movw %ax,%ds
    movw %ax,%es
    movw %ax,%ss
    movw $0x18,%ax
    ltr %ax
    ret
.global x86_lidt_load
x86_lidt_load:
    lidt (%rdi)
    ret
.section .note.GNU-stack,"",@progbits

#include <kernel/config.h>

.section .text.boot,"ax",@progbits
.global _start
.type _start,@function
.extern kernel_main

_start:
    cli
    cld
    leaq kernel_stack_top(%rip), %rsp
    andq $-16, %rsp
    xorq %rbp, %rbp
    call kernel_main
.Lhalt:
    cli
    hlt
    jmp .Lhalt
.size _start, .-_start

.section .bss.stack,"aw",@nobits
.balign 16
kernel_stack_bottom:
    .skip RADISHOS_BOOT_STACK_SIZE
kernel_stack_top:

.section .note.GNU-stack,"",@progbits

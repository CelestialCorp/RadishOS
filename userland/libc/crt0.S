.text
.global _start
.type _start,@function
/* CRT entry: the kernel enters at _start with a 16-byte aligned user
 * stack and no arguments (M5 bootstrap has no argv contract). */
_start:
    xorq %rbp, %rbp
    andq $-16, %rsp
    call main
    movq %rax, %rdi
    movq $2, %rax                 /* RADISH_SYSCALL_PROCESS_EXIT */
    syscall
    hlt
.size _start,.-_start
.section .note.GNU-stack,"",@progbits

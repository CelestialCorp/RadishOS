.section .text.boot,"ax",@progbits
.global _start
.type _start,@function
.extern kernel_main

_start:
    cli
    call kernel_main
.Lhalt:
    hlt
    jmp .Lhalt
.size _start, .-_start

.section .note.GNU-stack,"",@progbits

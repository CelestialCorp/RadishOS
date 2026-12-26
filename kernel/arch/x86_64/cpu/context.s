.text
.global x86_context_switch
.type x86_context_switch,@function
/* void x86_context_switch(uintptr_t **old_rsp, uintptr_t *new_rsp); */
x86_context_switch:
    pushfq
    pushq %rbx
    pushq %rbp
    pushq %r12
    pushq %r13
    pushq %r14
    pushq %r15
    movq %rsp,(%rdi)
    movq %rsi,%rsp
    popq %r15
    popq %r14
    popq %r13
    popq %r12
    popq %rbp
    popq %rbx
    popfq
    ret
.size x86_context_switch,.-x86_context_switch
.section .note.GNU-stack,"",@progbits

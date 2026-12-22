#ifndef RADISHOS_X86_64_TSS_H
#define RADISHOS_X86_64_TSS_H
#include <stdint.h>
#include <stdbool.h>
typedef struct __attribute__((packed)) {
    uint32_t reserved0;
    uint64_t rsp0, rsp1, rsp2, reserved1;
    uint64_t ist1, ist2, ist3, ist4, ist5, ist6, ist7;
    uint64_t reserved2;
    uint16_t reserved3, iomap_base;
} x86_tss_t;
void x86_tss_init(void);
bool x86_tss_verify(void);
const x86_tss_t *x86_tss_get(void);
void x86_tss_set_rsp0(uint64_t stack_top);
#endif

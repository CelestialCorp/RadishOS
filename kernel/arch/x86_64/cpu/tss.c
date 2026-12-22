#include "tss.h"
#include <stddef.h>
#define STACK_SIZE 16384u
static x86_tss_t tss __attribute__((aligned(16)));
static uint8_t rsp0_stack[STACK_SIZE] __attribute__((aligned(16)));
static uint8_t df_stack[STACK_SIZE] __attribute__((aligned(16)));
static uint8_t nmi_stack[STACK_SIZE] __attribute__((aligned(16)));
static uint8_t mc_stack[STACK_SIZE] __attribute__((aligned(16)));
void x86_tss_init(void)
{
    tss = (x86_tss_t){0};
    tss.rsp0 = (uint64_t)(uintptr_t)(rsp0_stack + sizeof(rsp0_stack));
    tss.ist1 = (uint64_t)(uintptr_t)(df_stack + sizeof(df_stack));
    tss.ist2 = (uint64_t)(uintptr_t)(nmi_stack + sizeof(nmi_stack));
    tss.ist3 = (uint64_t)(uintptr_t)(mc_stack + sizeof(mc_stack));
    tss.iomap_base = (uint16_t)sizeof(tss);
}
const x86_tss_t *x86_tss_get(void) { return &tss; }

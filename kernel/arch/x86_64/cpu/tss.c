#include "tss.h"
#include <stddef.h>
#include <stdbool.h>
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
void x86_tss_set_rsp0(uint64_t stack_top)
{
    if(stack_top!=0 && (stack_top&0x0fu)==0u)tss.rsp0=stack_top;
}
bool x86_tss_verify(void)
{
    return tss.rsp0!=0u && tss.ist1!=0u && tss.ist2!=0u && tss.ist3!=0u &&
           (tss.rsp0&0x0fu)==0u && (tss.ist1&0x0fu)==0u &&
           (tss.ist2&0x0fu)==0u && (tss.ist3&0x0fu)==0u &&
           tss.iomap_base==(uint16_t)sizeof(tss) &&
           tss.ist4==0u && tss.ist5==0u && tss.ist6==0u && tss.ist7==0u;
}

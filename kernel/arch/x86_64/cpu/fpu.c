#include "fpu.h"
#include <stdint.h>
#include "cpu.h"
static uint8_t initial_state[X86_FPU_STATE_SIZE] __attribute__((aligned(16)));
static bool initialized;
bool x86_fpu_init(void)
{
    const x86_cpu_info_t *info=x86_cpu_get_info();
    if(info==0 || !info->features.fxsr || !info->features.sse) return false;
    uint64_t cr0=0,cr4=0;
    __asm__ volatile("mov %%cr0,%0":"=r"(cr0));
    cr0&=~((1ull<<2)|(1ull<<3));
    cr0|=(1ull<<1)|(1ull<<5);
    __asm__ volatile("mov %0,%%cr0"::"r"(cr0):"memory");
    __asm__ volatile("mov %%cr4,%0":"=r"(cr4));
    cr4|=(1ull<<9)|(1ull<<10);
    __asm__ volatile("mov %0,%%cr4"::"r"(cr4):"memory");
    __asm__ volatile("fninit");
    uint32_t mxcsr=0x1f80u;
    __asm__ volatile("ldmxcsr %0"::"m"(mxcsr));
    x86_fpu_save(initial_state);
    initialized=true;
    return true;
}
bool x86_fpu_is_initialized(void){return initialized;}
void x86_fpu_state_init(void *state)
{
    if(!initialized || state==0 || ((uintptr_t)state&15u)!=0u) return;
    const uint8_t *src=initial_state;
    uint8_t *dst=(uint8_t *)state;
    for(size_t i=0;i<X86_FPU_STATE_SIZE;++i) dst[i]=src[i];
}
void x86_fpu_save(void *state)
{
    if(state!=0) __asm__ volatile("fxsave64 (%0)"::"r"(state):"memory");
}
void x86_fpu_restore(const void *state)
{
    if(state!=0) __asm__ volatile("fxrstor64 (%0)"::"r"(state):"memory");
}

#include "cpuid.h"
cpuid_result_t x86_cpuid(uint32_t leaf, uint32_t subleaf)
{
    cpuid_result_t r;
    __asm__ volatile ("cpuid" : "=a"(r.eax), "=b"(r.ebx), "=c"(r.ecx), "=d"(r.edx) : "a"(leaf), "c"(subleaf));
    return r;
}
uint32_t x86_cpuid_max_leaf(void) { return x86_cpuid(0, 0).eax; }

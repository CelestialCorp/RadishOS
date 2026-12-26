#include "msr.h"
#include "cpuid.h"
static bool msr_supported(void)
{
    return x86_cpuid_max_leaf() >= 1u && (x86_cpuid(1, 0).edx & (1u << 5)) != 0;
}
bool x86_rdmsr(uint32_t index, uint64_t *value)
{
    if (value == 0 || !msr_supported()) return false;
    uint32_t lo, hi;
    __asm__ volatile ("rdmsr" : "=a"(lo), "=d"(hi) : "c"(index));
    *value = ((uint64_t)hi << 32) | lo;
    return true;
}
bool x86_wrmsr(uint32_t index, uint64_t value)
{
    if (!msr_supported()) return false;
    __asm__ volatile ("wrmsr" : : "a"((uint32_t)value), "d"((uint32_t)(value >> 32)), "c"(index));
    return true;
}

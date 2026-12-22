#ifndef RADISHOS_X86_64_CPUID_H
#define RADISHOS_X86_64_CPUID_H
#include <stdint.h>
typedef struct { uint32_t eax, ebx, ecx, edx; } cpuid_result_t;
cpuid_result_t x86_cpuid(uint32_t leaf, uint32_t subleaf);
uint32_t x86_cpuid_max_leaf(void);
#endif

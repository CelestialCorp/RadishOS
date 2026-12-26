#ifndef RADISHOS_X86_64_MSR_H
#define RADISHOS_X86_64_MSR_H
#include <stdbool.h>
#include <stdint.h>
bool x86_rdmsr(uint32_t index, uint64_t *value);
bool x86_wrmsr(uint32_t index, uint64_t value);
#endif

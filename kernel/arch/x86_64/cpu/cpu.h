#ifndef RADISHOS_X86_64_CPU_H
#define RADISHOS_X86_64_CPU_H
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    bool msr;
    bool apic;
    bool x2apic;
    bool tsc;
    bool pat;
    bool fxsr;
    bool sse;
    bool sse2;
    bool nx;
    bool long_mode;
    bool avx;
    bool hypervisor;
} x86_cpu_features_t;

typedef struct {
    char vendor[13];
    char brand[49];
    uint32_t max_basic_leaf;
    uint32_t max_extended_leaf;
    uint8_t family;
    uint8_t model;
    uint8_t stepping;
    uint8_t physical_address_bits;
    uint8_t virtual_address_bits;
    x86_cpu_features_t features;
} x86_cpu_info_t;

bool x86_cpu_init(void);
const x86_cpu_info_t *x86_cpu_get_info(void);
#endif

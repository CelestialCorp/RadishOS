#ifndef RADISHOS_X86_64_APIC_H
#define RADISHOS_X86_64_APIC_H
#include <stdbool.h>
#include <stdint.h>
bool x86_apic_init(void);
bool x86_apic_is_x2(void);
bool x86_apic_read(uint32_t offset,uint32_t *value);
bool x86_apic_write(uint32_t offset,uint32_t value);
void x86_apic_eoi(void);
#endif

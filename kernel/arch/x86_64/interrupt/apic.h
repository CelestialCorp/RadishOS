#ifndef RADISHOS_X86_64_APIC_H
#define RADISHOS_X86_64_APIC_H
#include <stdbool.h>
void x86_apic_eoi(void);
bool x86_apic_init_x2(void);
bool x86_apic_x2_enabled(void);
#endif

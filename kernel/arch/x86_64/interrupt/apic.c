#include "apic.h"
#include "../cpu/cpuid.h"
#include "../cpu/msr.h"
#define IA32_APIC_BASE 0x1bu
#define APIC_BASE_ENABLE (1ull << 11)
#define APIC_BASE_X2 (1ull << 10)
#define CPUID_APIC (1u << 9)
#define CPUID_X2APIC (1u << 21)
#define X2APIC_EOI 0x80bu
static bool enabled;
static bool write_reg(uint32_t msr,uint64_t value) { return x86_wrmsr(msr,value); }
bool x86_apic_init_x2(void)
{
    if (x86_cpuid_max_leaf()<1u) return false;
    cpuid_result_t f=x86_cpuid(1,0);
    if ((f.edx&CPUID_APIC)==0 || (f.ecx&CPUID_X2APIC)==0) return false;
    uint64_t base=0;
    if (!x86_rdmsr(IA32_APIC_BASE,&base)) return false;
    base |= APIC_BASE_ENABLE | APIC_BASE_X2;
    if (!write_reg(IA32_APIC_BASE,base)) return false;
    if (!write_reg(0x80fu,0x1ffu)) return false;
    enabled=true;
    return true;
}
bool x86_apic_x2_enabled(void) { return enabled; }
void x86_apic_eoi(void) { if (enabled) (void)write_reg(X2APIC_EOI,0); }

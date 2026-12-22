#include "cpu.h"
#include "cpuid.h"

static x86_cpu_info_t cpu_info;
static bool initialized;

static void copy_u32_le(char *destination,uint32_t value)
{
    destination[0]=(char)(value&0xffu);
    destination[1]=(char)((value>>8)&0xffu);
    destination[2]=(char)((value>>16)&0xffu);
    destination[3]=(char)((value>>24)&0xffu);
}

bool x86_cpu_init(void)
{
    cpu_info=(x86_cpu_info_t){0};
    initialized=false;
    cpuid_result_t basic=x86_cpuid(0u,0u);
    cpu_info.max_basic_leaf=basic.eax;
    if (basic.eax<1u) return false;

    copy_u32_le(&cpu_info.vendor[0],basic.ebx);
    copy_u32_le(&cpu_info.vendor[4],basic.edx);
    copy_u32_le(&cpu_info.vendor[8],basic.ecx);
    cpu_info.vendor[12]='\\0';

    cpuid_result_t leaf1=x86_cpuid(1u,0u);
    uint32_t base_family=(leaf1.eax>>8)&0x0fu;
    uint32_t base_model=(leaf1.eax>>4)&0x0fu;
    uint32_t ext_family=(leaf1.eax>>20)&0xffu;
    uint32_t ext_model=(leaf1.eax>>16)&0x0fu;
    uint32_t family=base_family;
    uint32_t model=base_model;
    if (base_family==0x0fu) family+=ext_family;
    if (base_family==0x06u || base_family==0x0fu) model|=ext_model<<4;
    cpu_info.family=(uint8_t)family;
    cpu_info.model=(uint8_t)model;
    cpu_info.stepping=(uint8_t)(leaf1.eax&0x0fu);

    cpu_info.features.msr=(leaf1.edx&(1u<<5))!=0;
    cpu_info.features.tsc=(leaf1.edx&(1u<<4))!=0;
    cpu_info.features.apic=(leaf1.edx&(1u<<9))!=0;
    cpu_info.features.pat=(leaf1.edx&(1u<<16))!=0;
    cpu_info.features.fxsr=(leaf1.edx&(1u<<24))!=0;
    cpu_info.features.sse=(leaf1.edx&(1u<<25))!=0;
    cpu_info.features.sse2=(leaf1.edx&(1u<<26))!=0;
    cpu_info.features.x2apic=(leaf1.ecx&(1u<<21))!=0;
    cpu_info.features.avx=(leaf1.ecx&(1u<<28))!=0;
    cpu_info.features.hypervisor=(leaf1.ecx&(1u<<31))!=0;

    cpuid_result_t extended=x86_cpuid(0x80000000u,0u);
    cpu_info.max_extended_leaf=extended.eax;
    if (extended.eax>=0x80000001u) {
        cpuid_result_t ext1=x86_cpuid(0x80000001u,0u);
        cpu_info.features.nx=(ext1.edx&(1u<<20))!=0;
        cpu_info.features.long_mode=(ext1.edx&(1u<<29))!=0;
    }
    if (extended.eax>=0x80000004u) {
        for (uint32_t leaf=0;leaf<3u;++leaf) {
            cpuid_result_t part=x86_cpuid(0x80000002u+leaf,0u);
            uint32_t offset=leaf*16u;
            copy_u32_le(&cpu_info.brand[offset+0u],part.eax);
            copy_u32_le(&cpu_info.brand[offset+4u],part.ebx);
            copy_u32_le(&cpu_info.brand[offset+8u],part.ecx);
            copy_u32_le(&cpu_info.brand[offset+12u],part.edx);
        }
        cpu_info.brand[48]='\\0';
    }
    if (extended.eax>=0x80000008u) {
        cpuid_result_t address=x86_cpuid(0x80000008u,0u);
        cpu_info.physical_address_bits=(uint8_t)(address.eax&0xffu);
        cpu_info.virtual_address_bits=(uint8_t)((address.eax>>8)&0xffu);
    }
    initialized=true;
    return cpu_info.features.msr && cpu_info.features.apic &&
           cpu_info.features.long_mode;
}

const x86_cpu_info_t *x86_cpu_get_info(void)
{
    return initialized ? &cpu_info : 0;
}

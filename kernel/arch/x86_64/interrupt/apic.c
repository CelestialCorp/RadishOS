#include "apic.h"
#include <stdint.h>
#include "boot/boot_info.h"
#include "boot/memory_map.h"
#include "../cpu/cpuid.h"
#include "../cpu/msr.h"
#include "debug/log.h"
#include "debug/format.h"
#include "debug/serial.h"

#define IA32_APIC_BASE 0x1bu
#define APIC_BASE_ENABLE (1ull << 11)
#define APIC_BASE_X2 (1ull << 10)
#define APIC_BASE_ADDRESS 0x000ffffffffff000ull
#define CPUID_APIC (1u << 9)
#define CPUID_X2APIC (1u << 21)
#define APIC_SVR 0x0f0u
#define APIC_EOI 0x0b0u
#define PTE_PRESENT 1ull
#define PTE_LARGE (1ull << 7)
#define PAGE_ADDRESS_MASK 0x000ffffffffff000ull

static bool enabled;
static bool x2_mode;
static volatile uint32_t *mmio;
static bool write_msr(uint32_t index,uint64_t value) { return x86_wrmsr(index,value); }

static bool canonical_hhdm_pointer(uint64_t address)
{
    return address >= 0xffff800000000000ull;
}

static bool hhdm_virtual_mapped(uint64_t virtual_address,uint64_t hhdm)
{
    uint64_t cr3=0;
    __asm__ volatile ("mov %%cr3,%0":"=r"(cr3));
    uint64_t table_physical=cr3&PAGE_ADDRESS_MASK;
    for (int level=4;level>=1;--level) {
        if (table_physical>UINT64_MAX-hhdm) return false;
        volatile uint64_t *table=(volatile uint64_t *)(uintptr_t)(hhdm+table_physical);
        unsigned int shift=(unsigned int)(12+9*(level-1));
        uint64_t entry=table[(virtual_address>>shift)&0x1ffu];
        if ((entry&PTE_PRESENT)==0) return false;
        if (level==1 || ((level==3 || level==2) && (entry&PTE_LARGE)!=0))
            return true;
        table_physical=entry&PAGE_ADDRESS_MASK;
    }
    return false;
}

static bool apic_region_is_safe(uint64_t physical)
{
    if (physical > UINT64_MAX - 4096u) return false;
    const uint64_t page_end = physical + 4096u;
    for (size_t i = 0; i < memory_map_count(); ++i) {
        const memory_region_t *region = memory_map_get(i);
        if (region == 0 || region->length == 0 ||
            region->base > UINT64_MAX - region->length) return false;
        uint64_t region_end = region->base + region->length;
        if (region->base < page_end && physical < region_end &&
            region->type != MEMORY_REGION_RESERVED &&
            region->type != MEMORY_REGION_RESERVED_MAPPED)
            return false;
    }
    /*
     * Limine may leave the architectural APIC MMIO page as a memory-map hole.
     * A hole is accepted only after the caller validates the HHDM page-table
     * mapping. Any described overlap must be explicitly reserved.
     */
    return true;
}

bool x86_apic_init(void)
{
    if (enabled) return true;
    if (x86_cpuid_max_leaf()<1u) { log_error("APIC: CPUID leaf 1 unavailable"); return false; }
    cpuid_result_t features=x86_cpuid(1,0);
    if ((features.edx&CPUID_APIC)==0) { log_error("APIC: CPU reports no local APIC"); return false; }

    uint64_t base=0;
    if (!x86_rdmsr(IA32_APIC_BASE,&base)) { log_error("APIC: IA32_APIC_BASE read failed"); return false; }
    if ((features.ecx&CPUID_X2APIC)!=0) {
        base|=APIC_BASE_ENABLE|APIC_BASE_X2;
        if (!write_msr(IA32_APIC_BASE,base) || !write_msr(0x80fu,0x1ffu))
            return false;
        x2_mode=true;
        enabled=true;
        return true;
    }

    /* xAPIC MMIO is allowed only after checking the base-revision-0 HHDM map. */
    if ((base&APIC_BASE_X2)!=0) { log_error("APIC: x2APIC already enabled but unavailable in CPUID"); return false; }
    base=(base|APIC_BASE_ENABLE)&~APIC_BASE_X2;
    if (!write_msr(IA32_APIC_BASE,base)) { log_error("APIC: enabling xAPIC failed"); return false; }
    uint64_t physical=base&APIC_BASE_ADDRESS;
    const boot_info_t *info=boot_info_get();
    if (info==0) { log_error("APIC: boot information unavailable"); return false; }
    if (!apic_region_is_safe(physical)) {
        log_error("APIC: MMIO page not classified as reserved in memory map");
        kprint_hex(physical); serial_write("\\n");
        for (size_t i=0;i<memory_map_count();++i) {
            const memory_region_t *region=memory_map_get(i);
            if (region==0) continue;
            if (physical>=region->base && physical-region->base<region->length) {
                log_error("APIC: covering memory map entry base/length/type");
                kprint_hex(region->base); serial_write(" "); kprint_hex(region->length);
                serial_write(" "); kprint_u64((uint64_t)region->type); serial_write("\\n");
            }
        }
        return false;
    }
    if (physical>UINT64_MAX-info->hhdm_offset) { log_error("APIC: HHDM address overflow"); return false; }
    uint64_t virtual_address=info->hhdm_offset+physical;
    if (!canonical_hhdm_pointer(virtual_address)) { log_error("APIC: HHDM address is not canonical"); return false; }
    if (!hhdm_virtual_mapped(virtual_address,info->hhdm_offset)) {
        log_error("APIC: HHDM page-table walk found no mapping");
        kprint_hex(virtual_address); serial_write("\\n");
        return false;
    }
    mmio=(volatile uint32_t *)(uintptr_t)virtual_address;
    if (mmio[APIC_SVR/4u]==0xffffffffu) { log_error("APIC: MMIO read returned all ones"); mmio=0; return false; }
    mmio[APIC_SVR/4u]=0x1ffu;
    x2_mode=false;
    enabled=true;
    return true;
}

bool x86_apic_is_x2(void) { return enabled&&x2_mode; }

bool x86_apic_read(uint32_t offset,uint32_t *value)
{
    if (!enabled || value==0 || (offset&0x0fu)!=0 || offset>0x3f0u) return false;
    if (x2_mode) {
        uint64_t raw=0;
        if (!x86_rdmsr(0x800u+(offset>>4),&raw)) return false;
        *value=(uint32_t)raw;
        return true;
    }
    if (mmio==0) return false;
    *value=mmio[offset/4u];
    return true;
}

bool x86_apic_write(uint32_t offset,uint32_t value)
{
    if (!enabled || (offset&0x0fu)!=0 || offset>0x3f0u) return false;
    if (x2_mode) return write_msr(0x800u+(offset>>4),value);
    if (mmio==0) return false;
    mmio[offset/4u]=value;
    return true;
}

void x86_apic_eoi(void) { (void)x86_apic_write(APIC_EOI,0); }

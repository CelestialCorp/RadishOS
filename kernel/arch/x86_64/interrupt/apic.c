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
#define PTE_WRITE (1ull << 1)
#define PTE_USER (1ull << 2)
#define PTE_PWT (1ull << 3)
#define PTE_PCD (1ull << 4)
#define PTE_LARGE (1ull << 7)
#define PAGE_ADDRESS_MASK 0x000ffffffffff000ull
#define LARGE_PAGE_ADDRESS_MASK 0x000fffffffe00000ull
#define APIC_MAP_CACHE_FLAGS (PTE_PWT|PTE_PCD)

static bool enabled;
static bool x2_mode;
static volatile uint32_t *mmio;
static uint64_t apic_pdpt[512] __attribute__((aligned(4096)));
static uint64_t apic_pd[512] __attribute__((aligned(4096)));
static uint64_t apic_pt[512] __attribute__((aligned(4096)));
static bool write_msr(uint32_t index,uint64_t value) { return x86_wrmsr(index,value); }

static bool canonical_hhdm_pointer(uint64_t address)
{
    return address >= 0xffff800000000000ull;
}

static bool virtual_to_physical(uint64_t virtual_address,uint64_t hhdm,
                                uint64_t *physical_address)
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
        if (level==3 && (entry&PTE_LARGE)!=0) {
            *physical_address=(entry&0x000fffffc0000000ull)|
                              (virtual_address&0x3fffffffull);
            return true;
        }
        if (level==2 && (entry&PTE_LARGE)!=0) {
            *physical_address=(entry&LARGE_PAGE_ADDRESS_MASK)|
                              (virtual_address&0x1fffffull);
            return true;
        }
        if (level==1) {
            *physical_address=(entry&PAGE_ADDRESS_MASK)|(virtual_address&0xfffull);
            return true;
        }
        table_physical=entry&PAGE_ADDRESS_MASK;
    }
    return false;
}

static bool get_or_create_table(volatile uint64_t *parent,unsigned int index,
                                uint64_t *storage,uint64_t hhdm,
                                volatile uint64_t **child)
{
    uint64_t entry=parent[index];
    if ((entry&PTE_PRESENT)!=0) {
        /* Parent U/S may be set; the leaf entry still enforces supervisor-only access. */
        if ((entry&PTE_LARGE)!=0 || (entry&PTE_WRITE)==0) {
            log_error("APIC: page-table parent permissions rejected");
            kprint_hex(entry); serial_write("\n");
            return false;
        }
        *child=(volatile uint64_t *)(uintptr_t)(hhdm+(entry&PAGE_ADDRESS_MASK));
        return true;
    }
    for (size_t i=0;i<512u;++i) storage[i]=0;
    uint64_t physical=0;
    if (!virtual_to_physical((uint64_t)(uintptr_t)storage,hhdm,&physical))
        return false;
    parent[index]=physical|PTE_PRESENT|PTE_WRITE;
    *child=storage;
    return true;
}

static bool apic_region_range_is_safe(uint64_t physical,uint64_t length)
{
    if (length==0 || physical>UINT64_MAX-length) return false;
    uint64_t end=physical+length;
    for (size_t i=0;i<memory_map_count();++i) {
        const memory_region_t *region=memory_map_get(i);
        if (region==0 || region->length==0 ||
            region->base>UINT64_MAX-region->length) return false;
        uint64_t region_end=region->base+region->length;
        if (region->base<end && physical<region_end &&
            region->type!=MEMORY_REGION_RESERVED &&
            region->type!=MEMORY_REGION_RESERVED_MAPPED) return false;
    }
    return true;
}

static bool map_apic_mmio(uint64_t physical,uint64_t hhdm)
{
    if (physical>UINT64_MAX-hhdm) return false;
    uint64_t virtual_address=hhdm+physical;
    if (!canonical_hhdm_pointer(virtual_address)) return false;
    uint64_t cr3=0;
    __asm__ volatile ("mov %%cr3,%0":"=r"(cr3));
    volatile uint64_t *pml4=(volatile uint64_t *)(uintptr_t)(hhdm+(cr3&PAGE_ADDRESS_MASK));
    volatile uint64_t *pdpt=0,*pd=0,*pt=0;
    unsigned int pml4_index=(unsigned int)((virtual_address>>39)&0x1ffu);
    unsigned int pdpt_index=(unsigned int)((virtual_address>>30)&0x1ffu);
    unsigned int pd_index=(unsigned int)((virtual_address>>21)&0x1ffu);
    unsigned int pt_index=(unsigned int)((virtual_address>>12)&0x1ffu);
    if (!get_or_create_table(pml4,pml4_index,apic_pdpt,hhdm,&pdpt) ||
        !get_or_create_table(pdpt,pdpt_index,apic_pd,hhdm,&pd))
        return false;

    uint64_t pde=pd[pd_index];
    if ((pde&PTE_PRESENT)!=0 && (pde&PTE_LARGE)!=0) {
        uint64_t large_base=physical&LARGE_PAGE_ADDRESS_MASK;
        if ((pde&LARGE_PAGE_ADDRESS_MASK)!=large_base ||
            (pde&PTE_WRITE)==0 || (pde&PTE_USER)!=0 ||
            !apic_region_range_is_safe(large_base,0x200000u)) {
            log_error("APIC: existing large-page permissions or range rejected");
            kprint_hex(pde); serial_write("\n");
            return false;
        }
        pd[pd_index]=pde|APIC_MAP_CACHE_FLAGS;
    } else {
        if (!get_or_create_table(pd,pd_index,apic_pt,hhdm,&pt)) return false;
        uint64_t pte=pt[pt_index];
        if ((pte&PTE_PRESENT)!=0) {
            if ((pte&PAGE_ADDRESS_MASK)!=(physical&PAGE_ADDRESS_MASK) ||
                (pte&PTE_WRITE)==0 || (pte&PTE_USER)!=0) {
                log_error("APIC: existing MMIO leaf permissions rejected");
                kprint_hex(pte); serial_write("\n");
                return false;
            }
            pt[pt_index]=pte|APIC_MAP_CACHE_FLAGS;
        } else {
            pt[pt_index]=(physical&PAGE_ADDRESS_MASK)|PTE_PRESENT|PTE_WRITE|
                         APIC_MAP_CACHE_FLAGS;
        }
    }
    __asm__ volatile ("invlpg (%0)"::"r"((uintptr_t)virtual_address):"memory");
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
        uint64_t base_readback=0,svr_readback=0;
        if (!write_msr(IA32_APIC_BASE,base) || !write_msr(0x80fu,0x1ffu) ||
            !x86_rdmsr(IA32_APIC_BASE,&base_readback) ||
            !x86_rdmsr(0x80fu,&svr_readback) ||
            (base_readback&(APIC_BASE_ENABLE|APIC_BASE_X2))!=
                (APIC_BASE_ENABLE|APIC_BASE_X2) ||
            (svr_readback&0x1ffu)!=0x1ffu) {
            log_error("APIC: x2APIC MSR readback verification failed");
            return false;
        }
        x2_mode=true;
        enabled=true;
        return true;
    }

    /* xAPIC uses one explicit UC HHDM mapping; no general VMM is required. */
    if ((base&APIC_BASE_X2)!=0) { log_error("APIC: x2APIC already enabled but unavailable in CPUID"); return false; }
    base=(base|APIC_BASE_ENABLE)&~APIC_BASE_X2;
    if (!write_msr(IA32_APIC_BASE,base)) { log_error("APIC: enabling xAPIC failed"); return false; }
    uint64_t base_readback=0;
    if (!x86_rdmsr(IA32_APIC_BASE,&base_readback) ||
        (base_readback&APIC_BASE_ENABLE)==0 || (base_readback&APIC_BASE_X2)!=0) {
        log_error("APIC: xAPIC base MSR readback verification failed");
        return false;
    }
    uint64_t physical=base_readback&APIC_BASE_ADDRESS;
    const boot_info_t *info=boot_info_get();
    if (info==0) { log_error("APIC: boot information unavailable"); return false; }
    if (!apic_region_range_is_safe(physical,4096u)) {
        log_error("APIC: MMIO page not classified as reserved in memory map");
        kprint_hex(physical); serial_write("\n");
        for (size_t i=0;i<memory_map_count();++i) {
            const memory_region_t *region=memory_map_get(i);
            if (region==0) continue;
            if (physical>=region->base && physical-region->base<region->length) {
                log_error("APIC: covering memory map entry base/length/type");
                kprint_hex(region->base); serial_write(" "); kprint_hex(region->length);
                serial_write(" "); kprint_u64((uint64_t)region->type); serial_write("\n");
            }
        }
        return false;
    }
    if (physical>UINT64_MAX-info->hhdm_offset) { log_error("APIC: HHDM address overflow"); return false; }
    uint64_t virtual_address=info->hhdm_offset+physical;
    if (!canonical_hhdm_pointer(virtual_address)) { log_error("APIC: HHDM address is not canonical"); return false; }
    if (!map_apic_mmio(physical,info->hhdm_offset)) {
        log_error("APIC: safe UC MMIO mapping failed");
        kprint_hex(virtual_address); serial_write("\n");
        return false;
    }
    mmio=(volatile uint32_t *)(uintptr_t)virtual_address;
    if (mmio[APIC_SVR/4u]==0xffffffffu) { log_error("APIC: MMIO read returned all ones"); mmio=0; return false; }
    mmio[APIC_SVR/4u]=0x1ffu;
    if ((mmio[APIC_SVR/4u]&0x1ffu)!=0x1ffu) {
        log_error("APIC: xAPIC spurious-vector register readback failed");
        mmio=0;
        return false;
    }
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

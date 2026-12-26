#include "gdt.h"
#include <stdint.h>
#include "tss.h"
typedef struct __attribute__((packed)) { uint16_t limit; uint64_t base; } gdtr_t;
static uint64_t gdt[7] __attribute__((aligned(16)));
extern void x86_gdt_load(const gdtr_t *gdtr);
static void set_tss(uint64_t base, uint32_t limit)
{
    gdt[3] = (uint64_t)(limit & 0xffffu) | ((base & 0xffffffu) << 16) |
             (0x89ull << 40) | ((uint64_t)((limit >> 16) & 0x0fu) << 48) |
             ((base & 0xff000000ull) << 32);
    gdt[4] = base >> 32;
}
bool x86_gdt_verify(void);
void x86_gdt_init(void)
{
    const x86_tss_t *tss = x86_tss_get();
    gdt[0] = 0;
    gdt[1] = 0x00af9a000000ffffull;
    gdt[2] = 0x00cf92000000ffffull;
    set_tss((uint64_t)(uintptr_t)tss, (uint32_t)(sizeof(*tss) - 1u));
    /* M5 ring-3 segments. Layout is fixed by the SYSRET return path:
     * SYSRET loads CS = STAR[63:48]+16 and SS = STAR[63:48]+8, so the
     * user code descriptor must sit exactly two slots above the user
     * data descriptor (0x33 / 0x2B). */
    gdt[5] = 0x00cff2000000ffffull; /* user data: DPL3, RW */
    gdt[6] = 0x00affa000000ffffull; /* user code: DPL3, L=1, ER */
    gdtr_t gdtr = { (uint16_t)(sizeof(gdt) - 1u), (uint64_t)(uintptr_t)gdt };
    x86_gdt_load(&gdtr);
}
bool x86_gdt_user_segments_ok(void)
{
    /* Slot5 = user data (DPL3), slot6 = user code (DPL3, L=1). */
    return gdt[5] == 0x00cff2000000ffffull &&
           gdt[6] == 0x00affa000000ffffull;
}
bool x86_gdt_verify(void)
{
    gdtr_t current;
    uint16_t tr=0,cs=0,ds=0,ss=0;
    __asm__ volatile ("sgdt %0":"=m"(current));
    __asm__ volatile ("str %0":"=r"(tr));
    __asm__ volatile ("mov %%cs,%0":"=r"(cs));
    __asm__ volatile ("mov %%ds,%0":"=r"(ds));
    __asm__ volatile ("mov %%ss,%0":"=r"(ss));
    uint64_t tss_base=((gdt[3]>>16)&0xffffffull)|
                      ((gdt[3]>>32)&0xff000000ull)|(gdt[4]<<32);
    uint32_t tss_limit=(uint32_t)(gdt[3]&0xffffu)|
                       (uint32_t)(((gdt[3]>>48)&0x0fu)<<16);
    return current.base==(uint64_t)(uintptr_t)gdt &&
           current.limit==(uint16_t)(sizeof(gdt)-1u) &&
           tr==0x18u && cs==0x08u && ds==0x10u && ss==0x10u &&
                      (gdt[3]&(1ull<<47))!=0 && ((gdt[3]>>40)&0x0fu)==0x0bu &&
           tss_base==(uint64_t)(uintptr_t)x86_tss_get() &&
           tss_limit==(uint32_t)(sizeof(x86_tss_t)-1u);
}

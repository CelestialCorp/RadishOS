#include "gdt.h"
#include <stdint.h>
#include "tss.h"
typedef struct __attribute__((packed)) { uint16_t limit; uint64_t base; } gdtr_t;
static uint64_t gdt[5] __attribute__((aligned(16)));
extern void x86_gdt_load(const gdtr_t *gdtr);
static void set_tss(uint64_t base, uint32_t limit)
{
    gdt[3] = (uint64_t)(limit & 0xffffu) | ((base & 0xffffffu) << 16) |
             (0x89ull << 40) | ((uint64_t)((limit >> 16) & 0x0fu) << 48) |
             ((base & 0xff000000ull) << 32);
    gdt[4] = base >> 32;
}
void x86_gdt_init(void)
{
    const x86_tss_t *tss = x86_tss_get();
    gdt[0] = 0;
    gdt[1] = 0x00af9a000000ffffull;
    gdt[2] = 0x00cf92000000ffffull;
    set_tss((uint64_t)(uintptr_t)tss, (uint32_t)(sizeof(*tss) - 1u));
    gdtr_t gdtr = { (uint16_t)(sizeof(gdt) - 1u), (uint64_t)(uintptr_t)gdt };
    x86_gdt_load(&gdtr);
}

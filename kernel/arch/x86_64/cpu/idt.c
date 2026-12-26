#include "idt.h"
#include <stdint.h>
#include "interrupts.h"
typedef struct __attribute__((packed)) {
    uint16_t low, selector;
    uint8_t ist, attributes;
    uint16_t middle;
    uint32_t high, reserved;
} idt_gate_t;
typedef struct __attribute__((packed)) { uint16_t limit; uint64_t base; } idtr_t;
static idt_gate_t idt[256] __attribute__((aligned(16)));
extern void x86_lidt_load(const idtr_t *idtr);
static void set_gate(unsigned int v, uintptr_t a, uint8_t ist)
{
    idt[v].low=(uint16_t)a; idt[v].selector=0x08;
    idt[v].ist=(uint8_t)(ist&7u); idt[v].attributes=0x8e;
    idt[v].middle=(uint16_t)(a>>16); idt[v].high=(uint32_t)(a>>32);
    idt[v].reserved=0;
}
bool x86_idt_verify(void);
void x86_idt_init(void)
{
    for (unsigned int v=0; v<256u; ++v) set_gate(v,x86_interrupt_stub_address(255u),0);
    for (unsigned int v=0; v<48u; ++v) {
        uint8_t ist = v==8u ? 1u : (v==2u ? 2u : (v==18u ? 3u : 0u));
        set_gate(v,x86_interrupt_stub_address(v),ist);
    }
    set_gate(64u,x86_interrupt_stub_address(64u),0);
    idtr_t idtr={(uint16_t)(sizeof(idt)-1u),(uint64_t)(uintptr_t)idt};
    x86_lidt_load(&idtr);
}
bool x86_idt_verify(void)
{
    idtr_t current;
    __asm__ volatile ("sidt %0":"=m"(current));
    if (current.base!=(uint64_t)(uintptr_t)idt || current.limit!=(uint16_t)(sizeof(idt)-1u))
        return false;
    for (unsigned int v=0;v<256u;++v)
        if ((idt[v].attributes&0x80u)==0 || idt[v].selector!=0x08u ||
            (idt[v].attributes&0x0fu)!=0x0eu) return false;
    return idt[8].ist==1u && idt[2].ist==2u && idt[18].ist==3u &&
           idt[64].ist==0u;
}

#include "timer.h"
#include "apic.h"
#include "../cpu/msr.h"
#include "debug/log.h"
#define PIT_CHANNEL2 0x42u
#define PIT_COMMAND 0x43u
#define PIT_GATE 0x61u
#define X2APIC_LVT_TIMER 0x832u
#define X2APIC_INITIAL_COUNT 0x838u
#define X2APIC_CURRENT_COUNT 0x839u
#define X2APIC_DIVIDE_CONFIG 0x83eu
#define TIMER_VECTOR 64u
#define PIT_10MS_COUNT 11932u
static volatile uint64_t ticks;
static void outb(uint16_t port,uint8_t value) { __asm__ volatile ("outb %0,%1"::"a"(value),"Nd"(port)); }
static uint8_t inb(uint16_t port) { uint8_t value; __asm__ volatile ("inb %1,%0":"=a"(value):"Nd"(port)); return value; }
static bool calibrate_apic(uint32_t *initial_count)
{
    uint64_t current=0;
    if (!x86_wrmsr(X2APIC_DIVIDE_CONFIG,0x3u) ||
        !x86_wrmsr(X2APIC_LVT_TIMER,(uint64_t)(TIMER_VECTOR|(1u<<16))) ||
        !x86_wrmsr(X2APIC_INITIAL_COUNT,0xffffffffu)) return false;
    outb(PIT_COMMAND,0xb0u);
    outb(PIT_CHANNEL2,(uint8_t)(PIT_10MS_COUNT&0xffu));
    outb(PIT_CHANNEL2,(uint8_t)(PIT_10MS_COUNT>>8));
    uint8_t gate=inb(PIT_GATE);
    gate=(uint8_t)((gate|1u)&(uint8_t)~2u);
    outb(PIT_GATE,gate);
    bool elapsed=false;
    for (uint32_t spin=0;spin<50000000u;++spin) {
        if ((inb(PIT_GATE)&0x20u)!=0) { elapsed=true; break; }
        __asm__ volatile ("pause");
    }
    gate=(uint8_t)(inb(PIT_GATE)&(uint8_t)~1u);
    outb(PIT_GATE,gate);
    if (!elapsed || !x86_rdmsr(X2APIC_CURRENT_COUNT,&current)) return false;
    uint64_t delta=0xffffffffu-(uint32_t)current;
    if (delta==0) return false;
    *initial_count=(uint32_t)delta;
    return true;
}
bool x86_timer_init(void)
{
    uint32_t count=0;
    if (!x86_apic_init_x2()) {
        log_warn("x2APIC unavailable; timer remains disabled");
        return false;
    }
    if (!calibrate_apic(&count)) {
        log_error("Local APIC timer calibration failed");
        return false;
    }
    ticks=0;
    if (!x86_wrmsr(X2APIC_LVT_TIMER,(uint64_t)(TIMER_VECTOR|(1u<<17))) ||
        !x86_wrmsr(X2APIC_INITIAL_COUNT,count)) {
        log_error("Local APIC timer programming failed");
        return false;
    }
    log_info("Local APIC x2APIC periodic timer initialized");
    return true;
}
void x86_timer_interrupt_handler(void) { ++ticks; x86_apic_eoi(); }
uint64_t x86_timer_ticks(void) { return ticks; }
bool x86_timer_wait_for_ticks(uint64_t count,uint64_t spin_limit)
{
    uint64_t start=ticks;
    for (uint64_t spin=0;spin<spin_limit;++spin) {
        if (ticks-start>=count) return true;
        __asm__ volatile ("pause");
    }
    return false;
}

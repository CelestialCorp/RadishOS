#include "timer.h"
#include "apic.h"
#include "proc/scheduler.h"
#include "debug/log.h"
#define PIT_CHANNEL2 0x42u
#define PIT_COMMAND 0x43u
#define PIT_GATE 0x61u
#define APIC_LVT_TIMER 0x320u
#define APIC_INITIAL_COUNT 0x380u
#define APIC_CURRENT_COUNT 0x390u
#define APIC_DIVIDE_CONFIG 0x3e0u
#define TIMER_VECTOR 64u
#define PIT_10MS_COUNT 11932u
static volatile uint64_t ticks;
static void outb(uint16_t port,uint8_t value) { __asm__ volatile ("outb %0,%1"::"a"(value),"Nd"(port)); }
static uint8_t inb(uint16_t port) { uint8_t value; __asm__ volatile ("inb %1,%0":"=a"(value):"Nd"(port)); return value; }
static bool calibrate_apic(uint32_t *initial_count)
{
    uint32_t current=0;
    if (!x86_apic_write(APIC_DIVIDE_CONFIG,0x3u) ||
        !x86_apic_write(APIC_LVT_TIMER,TIMER_VECTOR|(1u<<16)) ||
        !x86_apic_write(APIC_INITIAL_COUNT,0xffffffffu)) return false;
    uint8_t gate = (uint8_t)(inb(PIT_GATE) & (uint8_t)~1u);
    outb(PIT_GATE, gate);
    outb(PIT_COMMAND,0xb0u);
    outb(PIT_CHANNEL2,(uint8_t)(PIT_10MS_COUNT&0xffu));
    outb(PIT_CHANNEL2,(uint8_t)(PIT_10MS_COUNT>>8));
    gate = (uint8_t)((inb(PIT_GATE) | 1u) & (uint8_t)~2u);
    outb(PIT_GATE,gate);
    bool elapsed=false;
    for (uint32_t spin=0;spin<50000000u;++spin) {
        if ((inb(PIT_GATE)&0x20u)!=0) { elapsed=true; break; }
        __asm__ volatile ("pause");
    }
    gate=(uint8_t)(inb(PIT_GATE)&(uint8_t)~1u);
    outb(PIT_GATE,gate);
    if (!elapsed || !x86_apic_read(APIC_CURRENT_COUNT,&current)) return false;
    uint64_t delta=0xffffffffu-current;
    if (delta==0) return false;
    *initial_count=(uint32_t)delta;
    return true;
}
bool x86_timer_init(void)
{
    uint32_t count=0;
    if (!x86_apic_init()) {
        log_error("Local APIC unavailable or its mapping is not safe");
        return false;
    }
    if (!calibrate_apic(&count)) {
        log_error("Local APIC timer calibration failed");
        return false;
    }
    ticks=0;
    if (!x86_apic_write(APIC_LVT_TIMER,TIMER_VECTOR|(1u<<17)) ||
        !x86_apic_write(APIC_INITIAL_COUNT,count)) {
        log_error("Local APIC timer programming failed");
        return false;
    }
    log_info(x86_apic_is_x2() ? "Local APIC x2APIC periodic timer initialized" :
                                "Local APIC xAPIC periodic timer initialized");
    return true;
}
void x86_timer_interrupt_handler(void) { ++ticks; x86_apic_eoi(); scheduler_tick(); }
uint64_t x86_timer_ticks(void) { return ticks; }
bool x86_timer_wait_for_ticks(uint64_t count)
{
    uint64_t start=ticks;
    uint64_t rflags=0;
    if (count==0) return true;
    __asm__ volatile ("pushfq; popq %0":"=r"(rflags));
    if ((rflags&(1ull<<9))==0) {
        log_error("Cannot wait for Local APIC ticks with interrupts disabled");
        return false;
    }
    while (ticks-start<count) __asm__ volatile ("hlt" ::: "memory");
    return true;
}

#ifndef RADISHOS_X86_64_TIMER_H
#define RADISHOS_X86_64_TIMER_H
#include <stdbool.h>
#include <stdint.h>
bool x86_timer_init(void);
void x86_timer_interrupt_handler(void);
uint64_t x86_timer_ticks(void);
bool x86_timer_wait_for_ticks(uint64_t count,uint64_t spin_limit);
#endif

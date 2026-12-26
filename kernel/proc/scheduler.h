#ifndef RADISHOS_KERNEL_PROC_SCHEDULER_H
#define RADISHOS_KERNEL_PROC_SCHEDULER_H
#include <stdbool.h>
#include "thread.h"
bool scheduler_init(void);
bool scheduler_start(void);
/* M5: switch CR3 to `space` (null = kernel boot root). All address
 * space changes — schedule-time and explicit teardown — go through
 * this gatekeeper. Fails closed with a panic when the switch is not
 * possible (e.g. destroying the active space was not prevented). */
void scheduler_switch_address_space(void *space);
bool scheduler_is_initialized(void);
bool scheduler_is_started(void);
thread_t *scheduler_current(void);
bool scheduler_make_ready(thread_t *thread);
void scheduler_make_ready_locked(thread_t *thread);
void scheduler_yield(void);
void scheduler_tick(void);
void scheduler_block_current_locked(void);
void scheduler_exit_current(void) __attribute__((noreturn));
#endif

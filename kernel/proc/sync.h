#ifndef RADISHOS_KERNEL_PROC_SYNC_H
#define RADISHOS_KERNEL_PROC_SYNC_H
#include <stdbool.h>
#include <stdint.h>
#include "wait.h"
typedef uint64_t irq_flags_t;
typedef struct { volatile uint32_t locked; } spinlock_t;
typedef struct { struct thread *owner; wait_queue_t waiters; } mutex_t;
irq_flags_t irq_save(void);
void irq_restore(irq_flags_t flags);
void spinlock_init(spinlock_t *lock);
irq_flags_t spinlock_lock(spinlock_t *lock);
void spinlock_unlock(spinlock_t *lock,irq_flags_t flags);
void mutex_init(mutex_t *mutex);
bool mutex_lock(mutex_t *mutex);
bool mutex_unlock(mutex_t *mutex);
#endif

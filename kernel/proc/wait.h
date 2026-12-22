#ifndef RADISHOS_KERNEL_PROC_WAIT_H
#define RADISHOS_KERNEL_PROC_WAIT_H
#include <stdbool.h>
#include <stddef.h>
#include "thread.h"
typedef struct { thread_t *head,*tail; } wait_queue_t;
void wait_queue_init(wait_queue_t *queue);
bool wait_queue_wait(wait_queue_t *queue);
bool wait_queue_wake_one(wait_queue_t *queue);
size_t wait_queue_wake_all(wait_queue_t *queue);
void wait_queue_block_current_locked(wait_queue_t *queue);
bool wait_queue_wake_one_locked(wait_queue_t *queue);
#endif

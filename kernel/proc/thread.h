#ifndef RADISHOS_KERNEL_PROC_THREAD_H
#define RADISHOS_KERNEL_PROC_THREAD_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "task.h"
typedef enum {
    THREAD_NEW=0, THREAD_READY, THREAD_RUNNING, THREAD_BLOCKED, THREAD_TERMINATED
} thread_state_t;
typedef void (*thread_entry_t)(void *);
typedef struct thread {
    uint64_t id;
    thread_state_t state;
    task_t *task;
    thread_entry_t entry;
    void *argument;
    void *stack_allocation;
    size_t stack_size;
    uintptr_t *saved_rsp;
    uintptr_t stack_top;
    void *fpu_allocation;
    void *fpu_state;
    struct thread *run_next;
    struct thread *wait_next;
    struct thread *task_next;
} thread_t;
thread_t *thread_create(task_t *task,thread_entry_t entry,void *argument);
bool thread_start(thread_t *thread);
bool thread_destroy(thread_t *thread);
thread_t *thread_current(void);
void thread_exit(void) __attribute__((noreturn));
#endif

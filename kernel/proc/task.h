#ifndef RADISHOS_KERNEL_PROC_TASK_H
#define RADISHOS_KERNEL_PROC_TASK_H
#include <stdbool.h>
#include <stdint.h>
struct thread;
/* task_create returns one owner reference. task_destroy consumes it when no threads or extra references remain. */
typedef struct task {
    uint64_t id;
    uint32_t references;
    void *address_space;
    struct thread *threads;
    struct task *next;
    bool kernel_task;
    bool destroying;
    void *process; /* M5: owning process_t, null for kernel tasks */
} task_t;
bool task_system_init(void);
task_t *task_kernel(void);
task_t *task_create(void *address_space);
bool task_acquire(task_t *task);
bool task_release(task_t *task);
bool task_destroy(task_t *task);
bool task_attach_thread(task_t *task,struct thread *thread);
bool task_detach_thread(task_t *task,struct thread *thread);
#endif

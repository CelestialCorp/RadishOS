#ifndef RADISHOS_KERNEL_PROC_PROCESS_H
#define RADISHOS_KERNEL_PROC_PROCESS_H

#include <stdbool.h>
#include <stdint.h>
#include "task.h"
#include "thread.h"
#include "wait.h"
#include "mm/address_space.h"
#include "capability/handle_table.h"

/* M5 process layer: wraps an M4 task with user-mode lifecycle —
 * address space, capability handles, entry state and exit bookkeeping.
 * M5 processes are single-threaded; the task remains the M4 ownership
 * container and the scheduler reads task->address_space for CR3. */

typedef enum {
    PROCESS_REASON_NONE = 0,
    PROCESS_REASON_EXIT = 1,   /* explicit exit syscall */
    PROCESS_REASON_FAULT = 2,  /* killed by a user-mode fault */
    PROCESS_REASON_UNSAFE = 3  /* unsafe syscall return context */
} process_reason_t;

typedef struct process process_t;

/* Upper bound for a single mem_map/mem_unmap request (ABI limit). */
#define PROCESS_MAP_MAX_BYTES (64ull * 1024ull * 1024ull)

struct process {
    task_t *task;                 /* owned owner reference */
    address_space_t *space;       /* owned */
    thread_t *thread;             /* set by process_start */
    handle_table_t handles;
    uint64_t entry;               /* user entry point */
    uint64_t stack;               /* user stack pointer (top) */
    bool exited;
    int64_t exit_code;
    process_reason_t reason;
    uint64_t fault_detail;
    wait_queue_t exit_waiters;    /* kernel-side waiters for exit */
    uint64_t parent_pid;
    bool wait_collected;
    process_t *process_list_next;
    /* Tracked user pages (ELF + anonymous) freed at teardown. */
    uint64_t *page_virt;
    uint64_t *page_phys;
    uint32_t page_count;
    uint32_t page_capacity;
};

process_t *process_create_user(void);
bool process_set_image(process_t *process, uint64_t entry, uint64_t stack);
/* Map `page_count` anonymous user pages at a free address >= hint;
 * returns the base address or 0. */
uint64_t process_map_anonymous(process_t *process, uint64_t hint,
                               uint32_t page_count, uint64_t flags);
bool process_unmap(process_t *process, uint64_t address, uint32_t page_count);
/* Register an already-mapped page (ELF loader) for teardown. */
bool process_track_page(process_t *process, uint64_t virtual_address,
                        uint64_t physical_address);
bool process_start(process_t *process);
/* Install a root capability for `object` into the process handle
 * table (bootstrap grants: slots fill in creation order, so the
 * first grant of a fresh process is RADISH_BOOT_HANDLE_FIRST). */
bool process_grant_capability(process_t *process, kernel_object_t *object,
                              uint32_t rights);
process_t *process_current(void);
process_t *process_lookup_pid(uint64_t pid);
uint64_t process_wait_authorized(process_t *waiter, process_t *target);
/* Terminate the current process: resources released, waiters woken,
 * current thread exits. Never returns. */
void process_exit(int64_t code) __attribute__((noreturn));
void process_kill_current(process_reason_t reason, uint64_t detail)
    __attribute__((noreturn));
/* Block until the process exits; returns false when blocking is not
 * possible (scheduler not started) or arguments are invalid. */
bool process_wait_exit(process_t *process, int64_t *exit_code,
                       process_reason_t *reason);
bool process_wait_collect(process_t *process, int64_t *exit_code,
                          process_reason_t *reason, uint64_t *fault_detail);
bool process_wait_collect_nonblock(process_t *process, int64_t *exit_code,
                                   process_reason_t *reason,
                                   uint64_t *fault_detail);
/* Destroy a fully exited process, or abort an unstarted process with
 * no thread. Live/scheduled processes cannot be destroyed by this API. */
bool process_destroy(process_t *process);

static inline task_t *process_task(process_t *process)
{
    return process != 0 ? process->task : 0;
}
static inline uint64_t process_pid(process_t *process)
{
    return process != 0 && process->task != 0 ? process->task->id : 0u;
}
static inline handle_table_t *process_handles(process_t *process)
{
    return process != 0 ? &process->handles : 0;
}

#endif /* RADISHOS_KERNEL_PROC_PROCESS_H */

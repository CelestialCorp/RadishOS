#include "process.h"
#include "scheduler.h"
#include "sync.h"
#include "mm/heap.h"
#include "mm/pmm.h"
#include "arch/x86_64/memory/hhdm.h"
#include "arch/x86_64/memory/paging.h"
#include "arch/x86_64/cpu/user.h"
#include "panic.h"
#include <kernel/limits.h>
#include <abi/syscall.h>
#include <abi/capability.h>

#define PROCESS_PAGE_BATCH 8u
#define PROCESS_MAP_SCAN_LIMIT (1u << 20)

static process_t *process_list_head;

static bool track_page_locked(process_t *process, uint64_t virtual_address,
                              uint64_t physical_address)
{
    if (process->page_count == process->page_capacity) {
        uint32_t capacity = process->page_capacity == 0u
                                ? PROCESS_PAGE_BATCH
                                : process->page_capacity * 2u;
        if (capacity < process->page_capacity ||
            capacity > UINT32_MAX / sizeof(uint64_t))
            return false;
        uint64_t *virt = (uint64_t *)heap_alloc((size_t)capacity * sizeof(uint64_t));
        uint64_t *phys = (uint64_t *)heap_alloc((size_t)capacity * sizeof(uint64_t));
        if (virt == 0 || phys == 0) {
            if (virt != 0) (void)heap_free(virt);
            if (phys != 0) (void)heap_free(phys);
            return false;
        }
        for (uint32_t i = 0; i < process->page_count; ++i) {
            virt[i] = process->page_virt[i];
            phys[i] = process->page_phys[i];
        }
        if (process->page_virt != 0) (void)heap_free(process->page_virt);
        if (process->page_phys != 0) (void)heap_free(process->page_phys);
        process->page_virt = virt;
        process->page_phys = phys;
        process->page_capacity = capacity;
    }
    process->page_virt[process->page_count] = virtual_address;
    process->page_phys[process->page_count] = physical_address;
    ++process->page_count;
    return true;
}

process_t *process_create_user(void)
{
    process_t *process = (process_t *)heap_calloc(1, sizeof(*process));
    if (process == 0) return 0;
    address_space_t *space = (address_space_t *)heap_calloc(1, sizeof(*space));
    if (space == 0) {
        (void)heap_free(process);
        return 0;
    }
    if (!address_space_create(space)) {
        (void)heap_free(space);
        (void)heap_free(process);
        return 0;
    }
    task_t *task = task_create(space);
    if (task == 0) {
        (void)address_space_destroy(space);
        (void)heap_free(space);
        (void)heap_free(process);
        return 0;
    }
    wait_queue_init(&process->exit_waiters);
    handle_table_init(&process->handles);
    process->task = task;
    process->space = space;
    task->process = process;
    irq_flags_t flags = irq_save();
    process->process_list_next = process_list_head;
    process_list_head = process;
    irq_restore(flags);
    return process;
}

bool process_set_image(process_t *process, uint64_t entry, uint64_t stack)
{
    if (process == 0 || entry == 0 || stack == 0) return false;
    if (entry >= RADISH_USER_HALF_LIMIT || stack >= RADISH_USER_HALF_LIMIT)
        return false;
    if ((stack & 7u) != 0u) return false;
    process->entry = entry;
    process->stack = stack;
    return true;
}

bool process_track_page(process_t *process, uint64_t virtual_address,
                        uint64_t physical_address)
{
    if (process == 0 || virtual_address >= RADISH_USER_HALF_LIMIT ||
        (virtual_address & 0xfffull) != 0u || physical_address == 0u)
        return false;
    irq_flags_t flags = irq_save();
    bool ok = track_page_locked(process, virtual_address, physical_address);
    irq_restore(flags);
    return ok;
}

static bool range_is_free(address_space_t *space, uint64_t base, uint32_t count)
{
    for (uint32_t i = 0; i < count; ++i) {
        uint64_t physical = 0, page_flags = 0;
        if (address_space_translate(space, base + (uint64_t)i * KERNEL_PAGE_SIZE,
                                    &physical, &page_flags))
            return false;
    }
    return true;
}

uint64_t process_map_anonymous(process_t *process, uint64_t hint,
                               uint32_t page_count, uint64_t flags)
{
    if (process == 0 || process->space == 0 || page_count == 0u ||
        page_count > PROCESS_MAP_SCAN_LIMIT)
        return 0;
    if ((flags & RADISH_MEM_MAP_FLAGS_MASK) == 0u ||
        (flags & ~RADISH_MEM_MAP_FLAGS_MASK) != 0u)
        return 0;
    uint64_t x86_flags = X86_PAGE_USER;
    if ((flags & RADISH_MEM_WRITE) != 0u) x86_flags |= X86_PAGE_WRITE;
    if ((flags & RADISH_MEM_EXEC) == 0u) x86_flags |= X86_PAGE_NO_EXECUTE;
    if ((x86_flags & X86_PAGE_NO_EXECUTE) != 0u && !x86_paging_nx_supported())
        x86_flags &= ~X86_PAGE_NO_EXECUTE;
    uint64_t start = (hint != 0u) ? hint : RADISH_USER_MMAP_BASE;
    start &= ~(uint64_t)(KERNEL_PAGE_SIZE - 1u);
    if (start < RADISH_USER_MMAP_BASE) start = RADISH_USER_MMAP_BASE;
    if (start >= RADISH_USER_HALF_LIMIT) return 0;
    irq_flags_t irq = irq_save();
    uint64_t base = 0;
    uint64_t span = (uint64_t)page_count * KERNEL_PAGE_SIZE;
    for (uint64_t candidate = start; candidate < RADISH_USER_HALF_LIMIT;
         candidate += KERNEL_PAGE_SIZE) {
        if (candidate > RADISH_USER_HALF_LIMIT - span) break;
        if (range_is_free(process->space, candidate, page_count)) {
            base = candidate;
            break;
        }
    }
    if (base == 0) {
        irq_restore(irq);
        return 0;
    }
    for (uint32_t i = 0; i < page_count; ++i) {
        uint64_t virtual_address = base + (uint64_t)i * KERNEL_PAGE_SIZE;
        uint64_t physical = pmm_alloc_page();
        if (physical == 0) {
            if (i != 0u && !process_unmap(process, base, i))
                kernel_panic("anonymous mapping rollback failed");
            irq_restore(irq);
            return 0;
        }
        uint8_t *zero = (uint8_t *)x86_hhdm_phys_to_virt(physical);
        if (zero == 0) {
            (void)pmm_free_page(physical);
            if (i != 0u && !process_unmap(process, base, i))
                kernel_panic("anonymous mapping rollback failed");
            irq_restore(irq);
            return 0;
        }
        for (uint32_t b = 0; b < KERNEL_PAGE_SIZE; ++b) zero[b] = 0;
        if (!address_space_map_user_page(process->space, virtual_address,
                                         physical, x86_flags)) {
            (void)pmm_free_page(physical);
            if (i != 0u && !process_unmap(process, base, i))
                kernel_panic("anonymous mapping rollback failed");
            irq_restore(irq);
            return 0;
        }
        if (!track_page_locked(process, virtual_address, physical)) {
            uint64_t phys = 0;
            if (address_space_unmap_user_page(process->space, virtual_address, &phys))
                (void)pmm_free_page(phys);
            if (i != 0u && !process_unmap(process, base, i))
                kernel_panic("anonymous mapping rollback failed");
            irq_restore(irq);
            return 0;
        }
    }
    irq_restore(irq);
    return base;
}

bool process_unmap(process_t *process, uint64_t address, uint32_t page_count)
{
    if (process == 0 || process->space == 0 || page_count == 0u ||
        address >= RADISH_USER_HALF_LIMIT ||
        (address & (KERNEL_PAGE_SIZE - 1u)) != 0u)
        return false;
    irq_flags_t irq = irq_save();
    for (uint32_t i = 0; i < page_count; ++i) {
        uint64_t virtual_address = address + (uint64_t)i * KERNEL_PAGE_SIZE;
        uint64_t physical = 0;
        if (!address_space_unmap_user_page(process->space, virtual_address, &physical)) {
            irq_restore(irq);
            return false;
        }
        bool tracked = false;
        for (uint32_t t = 0; t < process->page_count; ++t) {
            if (process->page_virt[t] == virtual_address) {
                if (process->page_phys[t] != physical)
                    kernel_panic("process unmap page ownership mismatch");
                process->page_virt[t] = process->page_virt[process->page_count - 1u];
                process->page_phys[t] = process->page_phys[process->page_count - 1u];
                --process->page_count;
                tracked = true;
                break;
            }
        }
        if (!tracked) kernel_panic("process unmap page not tracked");
        if (!pmm_free_page(physical)) kernel_panic("process unmap PMM free failed");
    }
    irq_restore(irq);
    return true;
}

static void user_thread_entry(void *argument)
{
    process_t *process = (process_t *)argument;
    x86_enter_user(process->entry, process->stack);
    kernel_panic("x86_enter_user returned");
}

bool process_start(process_t *process)
{
    if (process == 0 || process->thread != 0 ||
        process->entry == 0 || process->stack == 0)
        return false;
    thread_t *thread = thread_create(process->task, user_thread_entry, process);
    if (thread == 0) return false;
    process->thread = thread;
    if (!thread_start(thread)) {
        process->thread = 0;
        (void)thread_destroy(thread);
        return false;
    }
    return true;
}

process_t *process_current(void)
{
    thread_t *thread = thread_current();
    if (thread == 0 || thread->task == 0 || thread->task->process == 0) return 0;
    return (process_t *)thread->task->process;
}

process_t *process_lookup_pid(uint64_t pid)
{
    if (pid == 0u) return 0;
    irq_flags_t flags = irq_save();
    for (process_t *process = process_list_head; process != 0;
         process = process->process_list_next) {
        if (process_pid(process) == pid) {
            irq_restore(flags);
            return process;
        }
    }
    irq_restore(flags);
    return 0;
}

uint64_t process_wait_authorized(process_t *waiter, process_t *target)
{
    if (waiter == 0 || target == 0) return false;
    return target->parent_pid == process_pid(waiter);
}

bool process_grant_capability(process_t *process, kernel_object_t *object,
                              uint32_t rights)
{
    if (process == 0 || object == 0) return false;
    cap_node_t *cap = cap_node_create_root(object, rights);
    if (cap == 0) return false;
    radish_handle_t handle = handle_table_insert(&process->handles, cap);
    if (handle == RADISH_HANDLE_INVALID) {
        cap_node_unref(cap);
        return false;
    }
    return true;
}

/* Close every handle and drop the address space. Runs in the exiting
 * thread with interrupts masked; idempotent. */
static void process_release_resources(process_t *process, bool switch_current_address_space)
{
    handle_table_t *table = &process->handles;
    for (uint32_t i = 1u; i < HANDLE_TABLE_SLOTS; ++i) {
        if (table->slots[i].cap == 0) continue;
        radish_handle_t handle =
            (radish_handle_t)((table->slots[i].generation << HANDLE_GENERATION_SHIFT) | i);
        (void)handle_table_close(table, handle);
    }
    /* Only the exiting process thread must switch away from its own CR3.
     * An unstarted process or a waiter destroying an exited process is
     * not executing in the target address space. */
    if (switch_current_address_space) scheduler_switch_address_space(0);
    if (process->space != 0 && process->space->valid) {
        for (uint32_t i = 0; i < process->page_count; ++i) {
            uint64_t physical = 0;
            if (!address_space_unmap_user_page(process->space, process->page_virt[i],
                                               &physical) ||
                physical != process->page_phys[i])
                kernel_panic("process teardown page ownership mismatch");
            if (!pmm_free_page(physical))
                kernel_panic("process teardown PMM free failed");
        }
        process->page_count = 0;
        (void)address_space_destroy(process->space);
    }
    if (process->task != 0) process->task->address_space = 0;
}

static void process_finish_exit(process_t *process, int64_t code,
                                process_reason_t reason, uint64_t detail)
{
    process->exited = true;
    process->exit_code = code;
    process->reason = reason;
    process->fault_detail = detail;
    process_release_resources(process, true);
    irq_flags_t flags = irq_save();
    (void)wait_queue_wake_all(&process->exit_waiters);
    irq_restore(flags);
    scheduler_exit_current();
}

void process_exit(int64_t code)
{
    process_t *process = process_current();
    if (process == 0) kernel_panic("process_exit outside a user process");
    process_finish_exit(process, code, PROCESS_REASON_EXIT, 0);
    kernel_panic("process_exit returned");
}

void process_kill_current(process_reason_t reason, uint64_t detail)
{
    process_t *process = process_current();
    if (process == 0) kernel_panic("user fault outside a user process");
    process_finish_exit(process, 0, reason, detail);
    kernel_panic("process_kill_current returned");
}

bool process_wait_exit(process_t *process, int64_t *exit_code,
                       process_reason_t *reason)
{
    if (process == 0) return false;
    /* Blocking is only possible once the scheduler runs; unlike the
     * M4 helper this does not require IF=1 at entry — the guaranteed
     * waker is the target process's own thread, which the scheduler
     * runs as soon as we block. */
    if (!scheduler_is_started()) return false;
    irq_flags_t flags = irq_save();
    while (!process->exited)
        wait_queue_block_current_locked(&process->exit_waiters);
    irq_restore(flags);
    if (exit_code != 0) *exit_code = process->exit_code;
    if (reason != 0) *reason = process->reason;
    return true;
}

bool process_wait_collect(process_t *process, int64_t *exit_code,
                          process_reason_t *reason, uint64_t *fault_detail)
{
    if (process == 0) return false;
    if (!scheduler_is_started()) return false;
    irq_flags_t flags = irq_save();
    if (process->wait_collected) {
        irq_restore(flags);
        return false;
    }
    while (!process->exited)
        wait_queue_block_current_locked(&process->exit_waiters);
    if (process->wait_collected) {
        irq_restore(flags);
        return false;
    }
    process->wait_collected = true;
    irq_restore(flags);
    if (exit_code != 0) *exit_code = process->exit_code;
    if (reason != 0) *reason = process->reason;
    if (fault_detail != 0) *fault_detail = process->fault_detail;
    return true;
}

bool process_wait_collect_nonblock(process_t *process, int64_t *exit_code,
                                   process_reason_t *reason,
                                   uint64_t *fault_detail)
{
    if (process == 0) return false;
    irq_flags_t flags = irq_save();
    if (process->wait_collected) {
        irq_restore(flags);
        return false;
    }
    if (!process->exited) {
        irq_restore(flags);
        return false;
    }
    process->wait_collected = true;
    irq_restore(flags);
    if (exit_code != 0) *exit_code = process->exit_code;
    if (reason != 0) *reason = process->reason;
    if (fault_detail != 0) *fault_detail = process->fault_detail;
    return true;
}

bool process_destroy(process_t *process)
{
    if (process == 0 || process->task == 0) return false;
    /* A process with no thread has never been scheduled and can be
     * aborted safely. A started process must first exit through the
     * normal lifecycle so no live thread loses its address space. */
    bool unstarted = !process->exited && process->thread == 0;
    if (!process->exited && !unstarted) return false;
    irq_flags_t flags = irq_save();
    process_t **cursor = &process_list_head;
    while (*cursor != 0 && *cursor != process)
        cursor = &(*cursor)->process_list_next;
    if (*cursor == process) *cursor = process->process_list_next;
    process->process_list_next = 0;
    irq_restore(flags);
    /* Idempotent cleanup also supports failed ELF/stack/capability setup. */
    process_release_resources(process, false);
    thread_t *thread = process->thread;
    if (thread != 0) {
        if (thread->state != THREAD_TERMINATED) return false;
        if (!thread_destroy(thread)) return false;
        process->thread = 0;
    }
    if (!task_destroy(process->task)) return false;
    process->task = 0;
    if (process->space != 0) {
        (void)heap_free(process->space);
        process->space = 0;
    }
    if (process->page_virt != 0) (void)heap_free(process->page_virt);
    if (process->page_phys != 0) (void)heap_free(process->page_phys);
    return heap_free(process);
}

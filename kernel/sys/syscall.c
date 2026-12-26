#include "arch/x86_64/cpu/syscall.h"
#include "arch/x86_64/cpu/interrupts.h"
#include "debug/log.h"
#include "debug/format.h"
#include "ipc/endpoint.h"
#include "mm/uaccess.h"
#include "panic.h"
#include "proc/process.h"
#include "proc/process_manager.h"
#include "proc/scheduler.h"
#include "proc/sync.h"
#include "proc/elf.h"
#include "initrd/initrd.h"
#include <kernel/limits.h>
#include <kernel/types.h>
#include <abi/capability.h>
#include <abi/errors.h>

#include "drivers/device.h"
#include "drivers/pci/pci.h"
#include <abi/ipc.h>
#include <abi/syscall.h>
#include "arch/x86_64/firmware/acpi.h"
#include <shared/protocol.h>
#include "drivers/serial/serial.h"

/* RadishOS native ABI v1 syscall dispatcher (ADR 0011).
 *
 * Contract enforced here:
 *  - the frame comes from ring 3 through the SYSCALL entry;
 *  - unknown or unimplemented numbers return a negative ABI error;
 *  - every user pointer goes through uaccess;
 *  - no syscall blocks while holding anything but masked interrupts,
 *    and blocking paths recheck their predicate after wakeup. */

#define RADISH_LOG_MESSAGE_MAX 199u

#if defined(RADISHOS_QEMU_TEST)
static uint32_t ipc_copy_fail_after = UINT32_MAX;

void syscall_test_fail_ipc_copy_after(uint32_t successful_copies)
{
    ipc_copy_fail_after = successful_copies;
}

static bool ipc_copy_to_user(void *destination, const void *source, size_t length)
{
    if (ipc_copy_fail_after != UINT32_MAX) {
        if (ipc_copy_fail_after == 0u) {
            ipc_copy_fail_after = UINT32_MAX;
            return false;
        }
    }
    bool copied = copy_to_user(destination, source, length);
    if (copied && ipc_copy_fail_after != UINT32_MAX) --ipc_copy_fail_after;
    return copied;
}
#else
static bool ipc_copy_to_user(void *destination, const void *source, size_t length)
{
    return copy_to_user(destination, source, length);
}
#endif

typedef int64_t (*syscall_fn_t)(process_t *process, uint64_t a1, uint64_t a2,
                                uint64_t a3, uint64_t a4, uint64_t a5, uint64_t a6);

static void u64_to_dec(uint64_t value, char *out, size_t capacity, size_t *length)
{
    char digits[20];
    size_t count = 0;
    if (value == 0) {
        digits[count++] = '0';
    } else {
        while (value != 0 && count < sizeof(digits)) {
            digits[count++] = (char)('0' + (value % 10u));
            value /= 10u;
        }
    }
    size_t written = 0;
    while (count > 0 && written + 1u < capacity) out[written++] = digits[--count];
    out[written] = '\0';
    *length = written;
}

static int64_t sys_abi_version(process_t *process, uint64_t info_pointer,
                               uint64_t requested, uint64_t a3, uint64_t a4,
                               uint64_t a5, uint64_t a6)
{
    RADISHOS_UNUSED(process); RADISHOS_UNUSED(a3); RADISHOS_UNUSED(a4);
    RADISHOS_UNUSED(a5); RADISHOS_UNUSED(a6);
    if (requested < RADISH_ABI_VERSION_MIN_SUPPORTED) return RADISH_ERR_VERSION;
    radish_abi_info_t info;
    info.version = (requested < RADISH_ABI_VERSION) ? (radish_u32)requested
                                                    : (radish_u32)RADISH_ABI_VERSION;
    info.flags = 0;
    info.syscall_count = RADISH_SYSCALL_COUNT;
    if (!copy_to_user((void *)(uintptr_t)info_pointer, &info, sizeof(info)))
        return RADISH_ERR_FAULT;
    return RADISH_OK;
}

static int64_t sys_log(process_t *process, uint64_t level, uint64_t pointer,
                       uint64_t length, uint64_t a4, uint64_t a5, uint64_t a6)
{
    RADISHOS_UNUSED(a4); RADISHOS_UNUSED(a5); RADISHOS_UNUSED(a6);
    if (level > RADISH_LOG_ERROR) return RADISH_ERR_INVALID;
    if (length > RADISH_LOG_MESSAGE_MAX) return RADISH_ERR_TOO_BIG;
    if (length == 0) return RADISH_OK;
    char message[RADISH_LOG_MESSAGE_MAX + 1u];
    if (!copy_from_user(message, (const void *)(uintptr_t)pointer, (size_t)length))
        return RADISH_ERR_FAULT;
    message[length] = '\0';
    char line[RADISH_LOG_MESSAGE_MAX + 40u];
    size_t offset = 0;
    const char *prefix = "[user pid=";
    for (const char *c = prefix; *c != '\0'; ++c) line[offset++] = *c;
    size_t pid_length = 0;
    char pid_digits[20];
    u64_to_dec(process_pid(process), pid_digits, sizeof(pid_digits), &pid_length);
    for (size_t i = 0; i < pid_length; ++i) line[offset++] = pid_digits[i];
    line[offset++] = ']';
    line[offset++] = ' ';
    for (size_t i = 0; i < length; ++i) line[offset++] = message[i];
    line[offset] = '\0';
    switch (level) {
    case RADISH_LOG_DEBUG: log_write(line); log_write("\n"); break;
    case RADISH_LOG_INFO: log_info(line); break;
    case RADISH_LOG_WARN: log_warn(line); break;
    default: log_error(line); log_write("\n"); break;
    }
    return RADISH_OK;
}

static int64_t sys_process_exit(process_t *process, uint64_t code, uint64_t a2,
                                uint64_t a3, uint64_t a4, uint64_t a5, uint64_t a6)
{
    RADISHOS_UNUSED(process); RADISHOS_UNUSED(a2); RADISHOS_UNUSED(a3);
    RADISHOS_UNUSED(a4); RADISHOS_UNUSED(a5); RADISHOS_UNUSED(a6);
    process_exit((int64_t)code);
}

static int64_t sys_process_id(process_t *process, uint64_t a1, uint64_t a2,
                              uint64_t a3, uint64_t a4, uint64_t a5, uint64_t a6)
{
    RADISHOS_UNUSED(a1); RADISHOS_UNUSED(a2); RADISHOS_UNUSED(a3);
    RADISHOS_UNUSED(a4); RADISHOS_UNUSED(a5); RADISHOS_UNUSED(a6);
    return (int64_t)process_pid(process);
}

static int64_t sys_yield(process_t *process, uint64_t a1, uint64_t a2,
                         uint64_t a3, uint64_t a4, uint64_t a5, uint64_t a6)
{
    RADISHOS_UNUSED(process); RADISHOS_UNUSED(a1); RADISHOS_UNUSED(a2);
    RADISHOS_UNUSED(a3); RADISHOS_UNUSED(a4); RADISHOS_UNUSED(a5); RADISHOS_UNUSED(a6);
    scheduler_yield();
    return RADISH_OK;
}

static int64_t sys_mem_map(process_t *process, uint64_t region_pointer,
                           uint64_t a2, uint64_t a3, uint64_t a4, uint64_t a5,
                           uint64_t a6)
{
    RADISHOS_UNUSED(a2); RADISHOS_UNUSED(a3); RADISHOS_UNUSED(a4);
    RADISHOS_UNUSED(a5); RADISHOS_UNUSED(a6);
    radish_mem_region_t region;
    if (!copy_from_user(&region, (const void *)(uintptr_t)region_pointer,
                        sizeof(region)))
        return RADISH_ERR_FAULT;
    if (region.reserved != 0u) return RADISH_ERR_INVALID;
    if (region.size == 0u || region.size > (uint64_t)PROCESS_MAP_MAX_BYTES)
        return RADISH_ERR_TOO_BIG;
    if ((region.size & (KERNEL_PAGE_SIZE - 1u)) != 0u) {
        /* Round up, but reject sizes that would wrap. */
        if (region.size > UINT64_MAX - (KERNEL_PAGE_SIZE - 1u))
            return RADISH_ERR_INVALID;
        region.size = (region.size + (KERNEL_PAGE_SIZE - 1u)) &
                      ~(uint64_t)(KERNEL_PAGE_SIZE - 1u);
    }
    uint64_t pages = region.size / KERNEL_PAGE_SIZE;
    uint64_t base = process_map_anonymous(process, region.address, (uint32_t)pages,
                                          region.flags);
    if (base == 0) return RADISH_ERR_NOMEM;
    region.address = base;
    region.size = pages * KERNEL_PAGE_SIZE;
    if (!copy_to_user((void *)(uintptr_t)region_pointer, &region, sizeof(region)))
        return RADISH_ERR_FAULT;
    return RADISH_OK;
}

static int64_t sys_mem_unmap(process_t *process, uint64_t address, uint64_t size,
                             uint64_t a3, uint64_t a4, uint64_t a5, uint64_t a6)
{
    RADISHOS_UNUSED(a3); RADISHOS_UNUSED(a4); RADISHOS_UNUSED(a5); RADISHOS_UNUSED(a6);
    if (size == 0u || size > (uint64_t)PROCESS_MAP_MAX_BYTES) return RADISH_ERR_TOO_BIG;
    if (size > UINT64_MAX - (KERNEL_PAGE_SIZE - 1u)) return RADISH_ERR_INVALID;
    uint64_t pages = (size + (KERNEL_PAGE_SIZE - 1u)) / KERNEL_PAGE_SIZE;
    if (!process_unmap(process, address, (uint32_t)pages)) return RADISH_ERR_NOT_FOUND;
    return RADISH_OK;
}

static int64_t sys_endpoint_create(process_t *process, uint64_t flags,
                                   uint64_t a2, uint64_t a3, uint64_t a4,
                                   uint64_t a5, uint64_t a6)
{
    RADISHOS_UNUSED(a2); RADISHOS_UNUSED(a3); RADISHOS_UNUSED(a4);
    RADISHOS_UNUSED(a5); RADISHOS_UNUSED(a6);
    if (flags != 0u) return RADISH_ERR_INVALID;
    endpoint_t *endpoint = endpoint_create();
    if (endpoint == 0) return RADISH_ERR_NOMEM;
    cap_node_t *cap =
        cap_node_create_root(&endpoint->object,
                             RADISH_RIGHT_SEND | RADISH_RIGHT_RECV | RADISH_RIGHT_DELEGATE);
    if (cap == 0) {
        (void)kernel_object_unref(&endpoint->object);
        return RADISH_ERR_NOMEM;
    }
    radish_handle_t handle = handle_table_insert(process_handles(process), cap);
    if (handle == RADISH_HANDLE_INVALID) {
        cap_node_unref(cap);
        return RADISH_ERR_NOMEM;
    }
    return (int64_t)handle;
}

static int64_t sys_handle_close(process_t *process, uint64_t handle,
                                uint64_t a2, uint64_t a3, uint64_t a4,
                                uint64_t a5, uint64_t a6)
{
    RADISHOS_UNUSED(a2); RADISHOS_UNUSED(a3); RADISHOS_UNUSED(a4);
    RADISHOS_UNUSED(a5); RADISHOS_UNUSED(a6);
    irq_flags_t irq = irq_save();
    bool closed = handle_table_close(process_handles(process), (radish_handle_t)handle);
    irq_restore(irq);
    if (!closed) return RADISH_ERR_BAD_HANDLE;
    return RADISH_OK;
}

static int64_t sys_ipc_send(process_t *process, uint64_t handle, uint64_t pointer,
                            uint64_t length, uint64_t flags, uint64_t cap_handle,
                            uint64_t cap_rights)
{
    handle_table_t *table = process_handles(process);
    cap_node_t *endpoint_cap =
        handle_table_lookup_rights(table, (radish_handle_t)handle, RADISH_RIGHT_SEND);
    if (endpoint_cap == 0) {
        return handle_table_lookup(table, (radish_handle_t)handle) == 0
                   ? RADISH_ERR_BAD_HANDLE
                   : RADISH_ERR_DENIED;
    }
    if (endpoint_cap->type != RADISH_OBJECT_ENDPOINT) return RADISH_ERR_TYPE;
    endpoint_t *endpoint = (endpoint_t *)endpoint_cap->object;
    if (length < RADISH_IPC_HEADER_SIZE ||
        length > RADISH_IPC_HEADER_SIZE + RADISH_IPC_PAYLOAD_MAX)
        return RADISH_ERR_TOO_BIG;
    if ((flags & ~RADISH_IPC_NONBLOCK) != 0u) return RADISH_ERR_INVALID;
    cap_node_t *source_cap = 0;
    if (cap_handle != 0u) {
        source_cap = handle_table_lookup_rights(table, (radish_handle_t)cap_handle,
                                                RADISH_RIGHT_DELEGATE);
        if (source_cap == 0)
            return handle_table_lookup(table, (radish_handle_t)cap_handle) == 0
                       ? RADISH_ERR_BAD_HANDLE
                       : RADISH_ERR_DENIED;
        if (cap_rights == 0u || (cap_rights & ~RADISH_RIGHT_MASK) != 0u)
            return RADISH_ERR_INVALID;
        if (cap_rights == source_cap->rights ||
            (cap_rights & ~source_cap->rights) != 0u)
            return RADISH_ERR_DENIED;
    } else if (cap_rights != 0u) {
        return RADISH_ERR_INVALID;
    }
    endpoint_message_t message;
    if (!copy_from_user(&message.header, (const void *)(uintptr_t)pointer,
                        RADISH_IPC_HEADER_SIZE))
        return RADISH_ERR_FAULT;
    if (!endpoint_header_valid(&message.header, (size_t)length)) return RADISH_ERR_INVALID;
    if (message.header.cap_handle != 0u) return RADISH_ERR_INVALID;
    if (message.header.length != 0u &&
        !copy_from_user(message.payload,
                        (const uint8_t *)(uintptr_t)pointer + RADISH_IPC_HEADER_SIZE,
                        message.header.length))
        return RADISH_ERR_FAULT;
    message.capability = 0;
    message.sender_pid = process_pid(process);
    irq_flags_t irq = irq_save();
    for (;;) {
        if (!cap_node_rights_check(endpoint_cap, RADISH_RIGHT_SEND)) {
            irq_restore(irq);
            return RADISH_ERR_DENIED;
        }
        if (endpoint->closed) {
            irq_restore(irq);
            return RADISH_ERR_CLOSED;
        }
        if (endpoint->count < RADISH_IPC_QUEUE_DEPTH) break;
        if ((flags & RADISH_IPC_NONBLOCK) != 0u) {
            irq_restore(irq);
            return RADISH_ERR_AGAIN;
        }
        wait_queue_block_current_locked(&endpoint->senders);
    }
    if (source_cap != 0) {
        if (!cap_node_rights_check(source_cap, RADISH_RIGHT_DELEGATE)) {
            irq_restore(irq);
            return RADISH_ERR_DENIED;
        }
        cap_node_t *derived = cap_node_derive(source_cap, (uint32_t)cap_rights);
        if (derived == 0) {
            irq_restore(irq);
            return RADISH_ERR_NOMEM;
        }
        message.capability = derived;
    }
    if (!endpoint_enqueue(endpoint, &message)) {
        irq_restore(irq);
        return RADISH_ERR_CLOSED;
    }
    irq_restore(irq);
    return (int64_t)length;
}

static int64_t sys_ipc_recv(process_t *process, uint64_t handle, uint64_t pointer,
                            uint64_t length, uint64_t flags, uint64_t a5,
                            uint64_t a6)
{
    RADISHOS_UNUSED(a6);
    handle_table_t *table = process_handles(process);
    cap_node_t *endpoint_cap =
        handle_table_lookup_rights(table, (radish_handle_t)handle, RADISH_RIGHT_RECV);
    if (endpoint_cap == 0) {
        return handle_table_lookup(table, (radish_handle_t)handle) == 0
                   ? RADISH_ERR_BAD_HANDLE
                   : RADISH_ERR_DENIED;
    }
    if (endpoint_cap->type != RADISH_OBJECT_ENDPOINT) return RADISH_ERR_TYPE;
    if (!cap_node_ref(endpoint_cap)) return RADISH_ERR_DENIED;

    endpoint_t *endpoint = (endpoint_t *)endpoint_cap->object;
    int64_t result = RADISH_ERR_FAULT;
    bool queue_reserved = false;
    bool handle_reserved = false;
    bool r1_held = false;
    radish_handle_t reserved_handle = RADISH_HANDLE_INVALID;
    radish_handle_t transferred = RADISH_HANDLE_INVALID;
    endpoint_message_t delivered;
    endpoint_message_t committed_message;
    uint32_t commit_head = 0u;

    if (length < RADISH_IPC_HEADER_SIZE) {
        result = RADISH_ERR_TOO_BIG;
        goto out;
    }
    if ((flags & ~RADISH_IPC_NONBLOCK) != 0u) {
        result = RADISH_ERR_INVALID;
        goto out;
    }

    irq_flags_t irq = irq_save();
    uint32_t total = 0;
    for (;;) {
        if (!cap_node_rights_check(endpoint_cap, RADISH_RIGHT_RECV)) {
            result = RADISH_ERR_DENIED;
            break;
        }
        if (endpoint->closed) {
            result = RADISH_ERR_CLOSED;
            break;
        }
        if (endpoint->count != 0u && !endpoint->receive_reserved) {
            endpoint_message_t *message = &endpoint->queue[endpoint->head];
            total = RADISH_IPC_HEADER_SIZE + message->header.length;
            if (length < total) {
                result = RADISH_ERR_TOO_BIG;
                break;
            }
            if (!uaccess_output_ok((void *)(uintptr_t)pointer, total) ||
                (a5 != 0u &&
                 !uaccess_output_ok((void *)(uintptr_t)a5, sizeof(radish_u64)))) {
                result = RADISH_ERR_FAULT;
                break;
            }
            if (a5 != 0u) {
                uint64_t message_start = pointer;
                uint64_t message_end = message_start + total;
                uint64_t pid_start = a5;
                uint64_t pid_end = pid_start + sizeof(radish_u64);
                if (message_start < pid_end && pid_start < message_end) {
                    result = RADISH_ERR_INVALID;
                    break;
                }
            }
            if (endpoint_receive_reserve(endpoint, &delivered)) {
                queue_reserved = true;
                commit_head = endpoint->head;
                if (delivered.capability != 0) {
                    /* Hold a private reference across the copy window and
                     * reserve a slot that normal lookup cannot resolve. */
                    if (!cap_node_ref(delivered.capability)) {
                        result = RADISH_ERR_NOMEM;
                        break;
                    }
                    r1_held = true;
                    if (!handle_table_reserve(table, &reserved_handle)) {
                        cap_node_unref(delivered.capability);
                        r1_held = false;
                        result = RADISH_ERR_NOMEM;
                        break;
                    }
                    handle_reserved = true;
                    transferred = reserved_handle;
                }
                break;
            }
        }
        if ((flags & RADISH_IPC_NONBLOCK) != 0u) {
            result = RADISH_ERR_AGAIN;
            break;
        }
        wait_queue_block_current_locked(&endpoint->receivers);
    }
    irq_restore(irq);
    if (!queue_reserved) goto out;

    /* Copy phase: the handle slot is reserved but unpublished. The user
     * can observe the handle value in the buffer, but no lookup, close or
     * revoke can resolve it before the commit below. */
    radish_ipc_header_t output_header = delivered.header;
    output_header.cap_handle = (radish_u32)transferred;
    uint8_t output[RADISH_IPC_HEADER_SIZE + RADISH_IPC_PAYLOAD_MAX];
    const uint8_t *header_bytes = (const uint8_t *)&output_header;
    for (uint32_t i = 0; i < RADISH_IPC_HEADER_SIZE; ++i)
        output[i] = header_bytes[i];
    for (uint32_t i = 0; i < delivered.header.length; ++i)
        output[RADISH_IPC_HEADER_SIZE + i] = delivered.payload[i];
    if (!ipc_copy_to_user((void *)(uintptr_t)pointer, output, total)) {
        result = RADISH_ERR_FAULT;
        goto rollback;
    }
    if (a5 != 0u &&
        !ipc_copy_to_user((void *)(uintptr_t)a5, &delivered.sender_pid,
                          sizeof(delivered.sender_pid))) {
        result = RADISH_ERR_FAULT;
        goto rollback;
    }

    /* Commit phase: dequeue the message and publish the slot in one
     * IRQ-critical section. If the queue commit succeeds but the slot
     * commit fails, restore the message and abort the reservation so the
     * syscall never returns with a partially committed state. */
    irq = irq_save();
    bool can_commit = !endpoint->closed &&
                      cap_node_rights_check(endpoint_cap, RADISH_RIGHT_RECV) &&
                      (delivered.capability == 0 || !delivered.capability->revoked);
    bool queue_committed = false;
    bool slot_committed = false;
    bool slot_failed = false;
    bool queue_restored = false;
    if (can_commit) {
        queue_committed = endpoint_receive_commit(endpoint, &committed_message);
        if (queue_committed && delivered.capability != 0) {
            slot_committed = handle_table_commit_reservation(table, reserved_handle,
                                                            delivered.capability);
            if (slot_committed) {
                r1_held = false; /* the slot now owns this reference */
            } else {
                slot_failed = true;
                queue_restored =
                    endpoint_receive_revert(endpoint, commit_head, &committed_message);
                handle_table_abort_reservation(table, reserved_handle);
                if (r1_held) {
                    cap_node_unref(delivered.capability);
                    r1_held = false;
                }
                handle_reserved = false;
            }
        }
    }
    irq_restore(irq);

    if (queue_committed && (delivered.capability == 0 || slot_committed)) {
        if (committed_message.capability != 0)
            cap_node_unref(committed_message.capability); /* queue reference */
        handle_reserved = false;
        queue_reserved = false;
        result = (int64_t)total;
        goto out;
    }

    /* Rollback: return an error with the message back in the queue (or
     * still reserved) and no published handle. */
    if (handle_reserved) {
        handle_table_abort_reservation(table, reserved_handle);
        handle_reserved = false;
    }
    if (r1_held) {
        cap_node_unref(delivered.capability);
        r1_held = false;
    }
    if (!queue_committed) {
        endpoint_receive_abort(endpoint);
    } else if (!queue_restored && committed_message.capability != 0) {
        /* Defensive only: the slot commit cannot fail after the IRQ-checked
         * reservation and revocation test. Drop the queue reference to
         * avoid leaking the capability if that invariant were violated. */
        cap_node_unref(committed_message.capability);
    }
    queue_reserved = false;
    result = slot_failed ? RADISH_ERR_NOMEM
                        : (can_commit ? RADISH_ERR_CLOSED : RADISH_ERR_DENIED);
    goto out;

rollback:
    if (handle_reserved) {
        handle_table_abort_reservation(table, reserved_handle);
        handle_reserved = false;
    }
    if (r1_held) {
        cap_node_unref(delivered.capability);
        r1_held = false;
    }
    if (queue_reserved) {
        endpoint_receive_abort(endpoint);
        queue_reserved = false;
    }
out:
    cap_node_unref(endpoint_cap);
    return result;
}

static int64_t sys_cap_derive(process_t *process, uint64_t handle,
                              uint64_t rights, uint64_t out_pointer,
                              uint64_t a4, uint64_t a5, uint64_t a6)
{
    RADISHOS_UNUSED(a4); RADISHOS_UNUSED(a5); RADISHOS_UNUSED(a6);
    handle_table_t *table = process_handles(process);
    irq_flags_t irq = irq_save();
    if (rights == 0u || (rights & ~RADISH_RIGHT_MASK) != 0u) {
        irq_restore(irq);
        return RADISH_ERR_INVALID;
    }
    cap_node_t *source =
        handle_table_lookup_rights(table, (radish_handle_t)handle, RADISH_RIGHT_DELEGATE);
    if (source == 0) {
        bool valid_handle = handle_table_lookup(table, (radish_handle_t)handle) != 0;
        irq_restore(irq);
        return valid_handle ? RADISH_ERR_DENIED : RADISH_ERR_BAD_HANDLE;
    }
    if (rights == source->rights || (rights & ~source->rights) != 0u) {
        irq_restore(irq);
        return RADISH_ERR_DENIED;
    }
    cap_node_t *derived = cap_node_derive(source, (uint32_t)rights);
    if (derived == 0) {
        bool still_delegable = cap_node_rights_check(source, RADISH_RIGHT_DELEGATE);
        irq_restore(irq);
        return still_delegable ? RADISH_ERR_NOMEM : RADISH_ERR_DENIED;
    }
    /* Keep interrupts masked through insertion: a parent revocation must
     * not race between linking the child and publishing its handle. The
     * user copy runs after restoring interrupts; on failure the just
     * published handle is closed again (owned only by this process, so
     * no other thread can observe or use it in between). */
    radish_handle_t new_handle = handle_table_insert(table, derived);
    if (new_handle == RADISH_HANDLE_INVALID) {
        cap_node_unref(derived);
        irq_restore(irq);
        return RADISH_ERR_NOMEM;
    }
    irq_restore(irq);
    radish_u32 value = (radish_u32)new_handle;
    if (!copy_to_user((void *)(uintptr_t)out_pointer, &value, sizeof(value))) {
        (void)handle_table_close(table, new_handle);
        return RADISH_ERR_FAULT;
    }
    return RADISH_OK;
}
static int64_t sys_cap_revoke(process_t *process, uint64_t handle, uint64_t a2,
                              uint64_t a3, uint64_t a4, uint64_t a5, uint64_t a6)
{
    RADISHOS_UNUSED(a2); RADISHOS_UNUSED(a3); RADISHOS_UNUSED(a4);
    RADISHOS_UNUSED(a5); RADISHOS_UNUSED(a6);
    irq_flags_t irq = irq_save();
    bool revoked = handle_table_revoke(process_handles(process), (radish_handle_t)handle);
    irq_restore(irq);
    if (!revoked) return RADISH_ERR_BAD_HANDLE;
    return RADISH_OK;
}

static int64_t sys_cap_query(process_t *process, uint64_t handle,
                             uint64_t out_pointer, uint64_t a3, uint64_t a4,
                             uint64_t a5, uint64_t a6)
{
    RADISHOS_UNUSED(a3); RADISHOS_UNUSED(a4); RADISHOS_UNUSED(a5); RADISHOS_UNUSED(a6);
    irq_flags_t irq = irq_save();
    cap_node_t *cap =
        handle_table_lookup_raw(process_handles(process), (radish_handle_t)handle);
    if (cap == 0) {
        irq_restore(irq);
        return RADISH_ERR_BAD_HANDLE;
    }
    radish_cap_info_t info;
    info.type = cap->type;
    info.rights = cap->rights;
    info.state = cap->revoked ? RADISH_CAP_STATE_REVOKED : RADISH_CAP_STATE_VALID;
    info.reserved = 0;
    irq_restore(irq);
    bool copied = copy_to_user((void *)(uintptr_t)out_pointer, &info, sizeof(info));
    return copied ? RADISH_OK : RADISH_ERR_FAULT;
}

/* Slot14 (device_query): bounded device metadata through a
 * RADISH_OBJECT_DEVICE capability holding RADISH_RIGHT_QUERY. It
 * exposes no register, IRQ, or DMA access. */
static int64_t sys_device_query(process_t *process, uint64_t handle,
                                uint64_t out_pointer, uint64_t a3,
                                uint64_t a4, uint64_t a5, uint64_t a6)
{
    RADISHOS_UNUSED(a3); RADISHOS_UNUSED(a4); RADISHOS_UNUSED(a5); RADISHOS_UNUSED(a6);
    irq_flags_t irq = irq_save();
    handle_table_t *table = process_handles(process);
    cap_node_t *cap =
        handle_table_lookup_rights(table, (radish_handle_t)handle, RADISH_RIGHT_QUERY);
    if (cap == 0) {
        bool valid_handle = handle_table_lookup(table, (radish_handle_t)handle) != 0;
        irq_restore(irq);
        return valid_handle ? RADISH_ERR_DENIED : RADISH_ERR_BAD_HANDLE;
    }
    if (cap->type != RADISH_OBJECT_DEVICE) {
        irq_restore(irq);
        return RADISH_ERR_TYPE;
    }
    const device_object_t *device = (const device_object_t *)cap->object;
    radish_device_info_t info;
    info.type = device->kind;
    info.flags = device->flags;
    info.block_size = device->block_size;
    info.block_count = device->block_count;
    irq_restore(irq);
    bool copied = copy_to_user((void *)(uintptr_t)out_pointer, &info, sizeof(info));
    return copied ? RADISH_OK : RADISH_ERR_FAULT;
}

/* Slot15 (device_enumerate): restituisce al chiamante una lista di
 * dispositivi scoperti (PCI + ACPI) con indirizzi BAR, GSI e tipo.
 * Non richiede capability: l'enumerazione e' informativa, l'accesso
 * alle risorse resta mediato da capability device. */
static int64_t sys_device_enumerate(process_t *process, uint64_t entries_pointer,
                                    uint64_t max_entries, uint64_t a3,
                                    uint64_t a4, uint64_t a5, uint64_t a6)
{
    RADISHOS_UNUSED(process); RADISHOS_UNUSED(a3); RADISHOS_UNUSED(a4);
    RADISHOS_UNUSED(a5); RADISHOS_UNUSED(a6);
    if (entries_pointer == 0 || max_entries == 0u)
        return RADISH_ERR_INVALID;

    /* Enumerare i dispositivi PCI già scoperti da pci_init(). The
     * candidate count is bounded by the PCI table (<= 256), so the
     * output-range check below walks at most 256 entries worth of
     * user pages regardless of the caller-supplied max_entries. */
    size_t pci_count = pci_device_count();
    uint64_t candidate = max_entries < (uint64_t)pci_count
                             ? max_entries
                             : (uint64_t)pci_count;
    if (candidate > (UINT64_MAX / sizeof(radish_device_entry_t)))
        return RADISH_ERR_INVALID;
    if (!uaccess_output_ok((void *)(uintptr_t)entries_pointer,
                           (size_t)(candidate * sizeof(radish_device_entry_t))))
        return RADISH_ERR_FAULT;

    uint64_t written = 0;
    for (size_t i = 0; i < pci_count && written < candidate; ++i) {
        const pci_device_t *pdev = pci_device_get(i);
        if (pdev == 0) continue;

        /* Build the entry entirely in kernel memory; user memory is
         * only touched by copy_to_user below, never dereferenced. */
        radish_device_entry_t entry;
        __builtin_memset(&entry, 0, sizeof(entry));
        entry.type = RADISH_DEVICE_NONE;
        entry.pci_bus = pdev->bus;
        entry.pci_device = pdev->device;
        entry.pci_function = pdev->function;
        entry.pci_vendor_id = pdev->vendor_id;
        entry.pci_device_id = pdev->device_id;
        entry.pci_class_code = pdev->class_code;
        entry.pci_subclass = pdev->subclass;

        /* Classifica il tipo dispositivo (PCI base classes). */
        if (pdev->vendor_id == 0x1af4u && pdev->device_id == 0x1042u)
            entry.type = RADISH_DEVICE_VIRTIO_BLOCK;
        else if (pdev->class_code == 0x06u)
            entry.type = RADISH_DEVICE_PCI_BRIDGE;
        else if (pdev->class_code == 0x01u && pdev->subclass == 0x01u)
            entry.type = RADISH_DEVICE_ATA;

        /* BAR memory decode: 32-bit and 64-bit (type 2) BARs. I/O
         * BARs and empty/unimplemented BARs are reported as 0. */
        for (uint32_t b = 0; b < 6u; ++b) {
            uint8_t offset = (uint8_t)(0x10u + 4u * b);
            uint32_t low = pci_config_read32(pdev->bus, pdev->device,
                                             pdev->function, offset);
            if (low == 0u || low == 0xffffffffu || (low & 1u) != 0u)
                continue;
            uint32_t bar_type = (low >> 1) & 0x3u;
            if (bar_type == 2u && b < 5u) {
                uint32_t high = pci_config_read32(
                    pdev->bus, pdev->device, pdev->function,
                    (uint8_t)(offset + 4u));
                if (high != 0xffffffffu)
                    entry.bar[b] =
                        ((uint64_t)high << 32) | (uint64_t)(low & 0xfffffff0u);
                ++b; /* the high half consumed the next BAR slot */
            } else {
                entry.bar[b] = (uint64_t)(low & 0xfffffff0u);
            }
        }

        /* GSI source is not resolved here: no Interrupt Source
         * Override routing table is retained yet, so the field stays
         * 0 ("unknown") rather than guessing from the INTx pin. */
        entry.gsi = 0u;

        uint64_t destination = entries_pointer +
                               written * sizeof(radish_device_entry_t);
        if (!copy_to_user((void *)(uintptr_t)destination, &entry,
                          sizeof(entry)))
            return RADISH_ERR_FAULT;
        ++written;
    }

    return (int64_t)written;
}

static int64_t sys_process_spawn(process_t *process, uint64_t info_pointer,
                                 uint64_t a2, uint64_t a3,
                                 uint64_t a4, uint64_t a5, uint64_t a6)
{
    RADISHOS_UNUSED(a2); RADISHOS_UNUSED(a3); RADISHOS_UNUSED(a4);
    RADISHOS_UNUSED(a5); RADISHOS_UNUSED(a6);
    if (process == 0) return RADISH_ERR_STATE;
    radish_spawn_info_t info;
    if (!copy_from_user(&info, (const void *)(uintptr_t)info_pointer,
                        sizeof(info)))
        return RADISH_ERR_FAULT;
    if (info.reserved0 != 0u || info.reserved1 != 0u ||
        info.reserved2 != 0u || info.reserved3 != 0u)
        return RADISH_ERR_INVALID;
    if (info.image_path_length == 0u ||
        info.image_path_length >= 128u)
        return RADISH_ERR_INVALID;
    char image_path[128];
    if (!copy_from_user(image_path,
                        (const void *)(uintptr_t)info.image_path_pointer,
                        (size_t)info.image_path_length))
        return RADISH_ERR_FAULT;
    bool nul_terminated = false;
    for (uint64_t i = 0; i < info.image_path_length; ++i) {
        if (image_path[i] == 0) {
            if (i != info.image_path_length - 1u) return RADISH_ERR_INVALID;
            nul_terminated = true;
            break;
        }
    }
    if (!nul_terminated) return RADISH_ERR_INVALID;

    cap_node_t *manager = handle_table_lookup_rights(
        process_handles(process), info.process_manager_handle,
        RADISH_RIGHT_SPAWN);
    if (manager == 0) return RADISH_ERR_DENIED;
    if (manager->object == 0 ||
        manager->object->type != RADISH_OBJECT_PROCESS_MANAGER)
        return RADISH_ERR_TYPE;

    uint64_t image_size = 0;
    const uint8_t *image = initrd_lookup_file(image_path, &image_size);
    if (image == 0 || image_size == 0u) return RADISH_ERR_NOT_FOUND;

    process_t *child = process_create_user();
    if (child == 0) return RADISH_ERR_NOMEM;
    child->parent_pid = process_pid(process);
    uint64_t entry = 0;
    if (!process_load_elf(child, image, (size_t)image_size, &entry)) {
        (void)process_destroy(child);
        return RADISH_ERR_INVALID;
    }
    uint64_t stack = process_map_anonymous(
        child, RADISH_USER_STACK_TOP - RADISH_USER_STACK_SIZE,
        (uint32_t)(RADISH_USER_STACK_SIZE / KERNEL_PAGE_SIZE),
        RADISH_MEM_READ | RADISH_MEM_WRITE);
    if (stack != RADISH_USER_STACK_TOP - RADISH_USER_STACK_SIZE ||
        !process_set_image(child, entry, RADISH_USER_STACK_TOP)) {
        (void)process_destroy(child);
        return RADISH_ERR_NOMEM;
    }

    /* The Supervisor is the only service bootstrap child that receives
     * the kernel-owned process-manager authority.  Other services receive
     * no spawn authority. */
    bool is_supervisor = info.image_path_length == 16u;
    if (is_supervisor) {
        const char *name = "boot/supervisor";
        for (uint64_t i = 0; i < 16u; ++i) {
            if (image_path[i] != name[i]) {
                is_supervisor = false;
                break;
            }
        }
    }
    if (is_supervisor) {
        kernel_object_t *object = process_manager_object();
        if (object == 0 ||
            !process_grant_capability(child, object,
                                      RADISH_RIGHT_SPAWN |
                                      RADISH_RIGHT_DELEGATE)) {
            (void)process_destroy(child);
            return RADISH_ERR_NOMEM;
        }
    }
    bool is_shell = info.image_path_length == 11u;
    if (is_shell) {
        const char *name = "boot/shell";
        for (uint64_t i = 0; i < 11u; ++i) {
            if (image_path[i] != name[i]) {
                is_shell = false;
                break;
            }
        }
    }
    if (is_shell) {
        kernel_object_t *object = process_manager_object();
        if (object == 0 ||
            !process_grant_capability(child, object, RADISH_RIGHT_SPAWN)) {
            (void)process_destroy(child);
            return RADISH_ERR_NOMEM;
        }
    }
    if (!process_start(child)) {
        (void)process_destroy(child);
        return RADISH_ERR_STATE;
    }
    return (int64_t)process_pid(child);
}

static int64_t sys_process_wait(process_t *process, uint64_t target_pid,
                                uint64_t flags, uint64_t info_pointer,
                                uint64_t a4, uint64_t a5, uint64_t a6)
{
    RADISHOS_UNUSED(a4); RADISHOS_UNUSED(a5); RADISHOS_UNUSED(a6);
    if ((flags & ~RADISH_PROCESS_WAIT_FLAGS_MASK) != 0u ||
        !uaccess_output_ok((void *)(uintptr_t)info_pointer,
                           sizeof(radish_wait_info_t)))
        return RADISH_ERR_INVALID;
    process_t *target = process_lookup_pid(target_pid);
    if (target == 0) return RADISH_ERR_NOT_FOUND;
    if (!process_wait_authorized(process, target))
        return RADISH_ERR_DENIED;
    int64_t exit_code = 0;
    process_reason_t reason = PROCESS_REASON_NONE;
    uint64_t fault_detail = 0;
    bool waited;
    if ((flags & RADISH_PROCESS_WAIT_NONBLOCK) != 0u)
        waited = process_wait_collect_nonblock(target, &exit_code, &reason,
                                               &fault_detail);
    else
        waited = process_wait_collect(target, &exit_code, &reason,
                                      &fault_detail);
    if (!waited)
        return (target->wait_collected) ? RADISH_ERR_STATE : RADISH_ERR_AGAIN;

    radish_wait_info_t info;
    info.pid = target_pid;
    info.exit_code = exit_code;
    info.reason = (radish_u32)reason;
    info.reserved0 = 0u;
    info.fault_detail = fault_detail;
    info.state = 1u;
    info.reserved1 = 0u;
    if (!copy_to_user((void *)(uintptr_t)info_pointer, &info, sizeof(info))) {
        return RADISH_ERR_FAULT;
    }
    if (!process_destroy(target))
        return RADISH_ERR_STATE;
    return RADISH_OK;
}

static int64_t sys_console_read(process_t *process, uint64_t output_pointer,
                                uint64_t flags, uint64_t a3, uint64_t a4,
                                uint64_t a5, uint64_t a6)
{
    RADISHOS_UNUSED(process); RADISHOS_UNUSED(a3); RADISHOS_UNUSED(a4);
    RADISHOS_UNUSED(a5); RADISHOS_UNUSED(a6);
    if ((flags & ~RADISH_CONSOLE_READ_NONBLOCK) != 0u)
        return RADISH_ERR_INVALID;
    if (!uaccess_output_ok((void *)(uintptr_t)output_pointer, 1u))
        return RADISH_ERR_FAULT;
    if (!serial_read_ready()) {
        if ((flags & RADISH_CONSOLE_READ_NONBLOCK) != 0u)
            return RADISH_ERR_AGAIN;
        for (;;) {
            scheduler_yield();
            if (serial_read_ready()) break;
        }
    }
    uint8_t value = 0;
    if (!serial_read(&value)) return RADISH_ERR_AGAIN;
    if (!copy_to_user((void *)(uintptr_t)output_pointer, &value, 1u))
        return RADISH_ERR_FAULT;
    return RADISH_OK;
}

static const syscall_fn_t syscall_table[RADISH_SYSCALL_COUNT] = {
    [RADISH_SYSCALL_ABI_VERSION] = sys_abi_version,
    [RADISH_SYSCALL_LOG] = sys_log,
    [RADISH_SYSCALL_PROCESS_EXIT] = sys_process_exit,
    [RADISH_SYSCALL_PROCESS_ID] = sys_process_id,
    [RADISH_SYSCALL_YIELD] = sys_yield,
    [RADISH_SYSCALL_MEM_MAP] = sys_mem_map,
    [RADISH_SYSCALL_MEM_UNMAP] = sys_mem_unmap,
    [RADISH_SYSCALL_IPC_ENDPOINT_CREATE] = sys_endpoint_create,
    [RADISH_SYSCALL_IPC_SEND] = sys_ipc_send,
    [RADISH_SYSCALL_IPC_RECV] = sys_ipc_recv,
    [RADISH_SYSCALL_HANDLE_CLOSE] = sys_handle_close,
    [RADISH_SYSCALL_CAP_DERIVE] = sys_cap_derive,
    [RADISH_SYSCALL_CAP_REVOKE] = sys_cap_revoke,
    [RADISH_SYSCALL_CAP_QUERY] = sys_cap_query,
    [RADISH_SYSCALL_DEVICE_QUERY] = sys_device_query,
    [RADISH_SYSCALL_DEVICE_ENUMERATE] = sys_device_enumerate,
    [RADISH_SYSCALL_PROCESS_SPAWN] = sys_process_spawn,
    [RADISH_SYSCALL_PROCESS_WAIT] = sys_process_wait,
    [RADISH_SYSCALL_CONSOLE_READ] = sys_console_read,
};

int64_t x86_syscall_dispatch(x86_interrupt_frame_t *frame)
{
    if (frame == 0) kernel_panic("null syscall frame");
    if ((frame->cs & 3u) != 3u) kernel_panic("syscall outside ring 3");
    if (frame->vector != X86_SYSCALL_VECTOR)
        kernel_panic("dispatched frame is not a syscall");
    process_t *process = process_current();
    if (process == 0) kernel_panic("syscall without a user process");
    uint64_t number = frame->rax;
    if (number >= RADISH_SYSCALL_COUNT || syscall_table[number] == 0)
        return RADISH_ERR_UNSUPPORTED;
    return syscall_table[number](process, frame->rdi, frame->rsi, frame->rdx,
                                 frame->r10, frame->r8, frame->r9);
}

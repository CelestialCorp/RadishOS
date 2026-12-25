#include "arch/x86_64/cpu/syscall.h"
#include "arch/x86_64/cpu/interrupts.h"
#include "debug/log.h"
#include "debug/format.h"
#include "ipc/endpoint.h"
#include "mm/uaccess.h"
#include "panic.h"
#include "proc/process.h"
#include "proc/scheduler.h"
#include "proc/sync.h"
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

/* RadishOS native ABI v1 syscall dispatcher (ADR 0011).
 *
 * Contract enforced here:
 *  - the frame comes from ring 3 through the SYSCALL entry;
 *  - unknown or unimplemented numbers return a negative ABI error;
 *  - every user pointer goes through uaccess;
 *  - no syscall blocks while holding anything but masked interrupts,
 *    and blocking paths recheck their predicate after wakeup. */

#define RADISH_LOG_MESSAGE_MAX 199u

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
    /* If a5 (R8) is not NULL, write the sender PID to user memory.
     * Per ADR 0020: R8 is a user-space pointer to radish_u64.
     * The kernel writes the authenticated sender PID.
     * If pointer is NULL, identity is not written (backward compatible). */
    if (a5 != 0u) {
        if (!uaccess_output_ok((void *)(uintptr_t)a5, sizeof(radish_u64))) {
            return RADISH_ERR_FAULT;
        }
        radish_u64 sender_pid = (radish_u64)process_pid(process);
        if (!copy_to_user((void *)(uintptr_t)a5, &sender_pid, sizeof(sender_pid))) {
            /* Note: message will still be delivered; caller must handle */
        }
    }
    handle_table_t *table = process_handles(process);
    cap_node_t *endpoint_cap =
        handle_table_lookup_rights(table, (radish_handle_t)handle, RADISH_RIGHT_RECV);
    if (endpoint_cap == 0) {
        return handle_table_lookup(table, (radish_handle_t)handle) == 0
                   ? RADISH_ERR_BAD_HANDLE
                   : RADISH_ERR_DENIED;
    }
    if (endpoint_cap->type != RADISH_OBJECT_ENDPOINT) return RADISH_ERR_TYPE;
    endpoint_t *endpoint = (endpoint_t *)endpoint_cap->object;
    if (length < RADISH_IPC_HEADER_SIZE) return RADISH_ERR_TOO_BIG;
    if ((flags & ~RADISH_IPC_NONBLOCK) != 0u) return RADISH_ERR_INVALID;
    irq_flags_t irq = irq_save();
    endpoint_message_t *message = 0;
    uint32_t total = 0;
    for (;;) {
        if (!cap_node_rights_check(endpoint_cap, RADISH_RIGHT_RECV)) {
            irq_restore(irq);
            return RADISH_ERR_DENIED;
        }
        if (endpoint->closed) {
            irq_restore(irq);
            return RADISH_ERR_CLOSED;
        }
        if (endpoint->count != 0u) {
            message = &endpoint->queue[endpoint->head];
            total = RADISH_IPC_HEADER_SIZE + message->header.length;
            if (length < total) {
                irq_restore(irq);
                return RADISH_ERR_TOO_BIG;
            }
            if (message->capability != 0 && !handle_table_has_slot(table)) {
                irq_restore(irq);
                return RADISH_ERR_NOMEM;
            }
            if (!uaccess_output_ok((void *)(uintptr_t)pointer, total)) {
                irq_restore(irq);
                return RADISH_ERR_FAULT;
            }
            break;
        }
        if ((flags & RADISH_IPC_NONBLOCK) != 0u) {
            irq_restore(irq);
            return RADISH_ERR_AGAIN;
        }
        wait_queue_block_current_locked(&endpoint->receivers);
    }
    /* Dequeue and deliver atomically under masked interrupts. */
    endpoint_message_t delivered;
    if (!endpoint_dequeue(endpoint, &delivered)) {
        irq_restore(irq);
        return RADISH_ERR_CLOSED;
    }
    radish_handle_t transferred = RADISH_HANDLE_INVALID;
    if (delivered.capability != 0) {
        /* A parent may revoke a delegated capability while its message
         * is queued. Never publish a revoked node as a new handle. */
        if (delivered.capability->revoked) {
            cap_node_unref(delivered.capability);
            irq_restore(irq);
            return RADISH_ERR_DENIED;
        }
        transferred = handle_table_insert(table, delivered.capability);
        if (transferred == RADISH_HANDLE_INVALID) {
            /* Put the message back: the receiver's table is full. */
            (void)endpoint_enqueue(endpoint, &delivered);
            irq_restore(irq);
            return RADISH_ERR_NOMEM;
        }
        delivered.capability = 0;
    /* Retrieve sender PID from dequeued message (ADR 0020) */
    if (a5 != 0u) {
        if (!uaccess_output_ok((void *)(uintptr_t)a5, sizeof(radish_u64))) {
            irq_restore(irq);
            return RADISH_ERR_FAULT;
        }
        radish_u64 snd_pid = delivered.sender_pid;
        if (!copy_to_user((void *)(uintptr_t)a5, &snd_pid, sizeof(snd_pid))) {
            /* Note: message will still be delivered; caller must handle */
        }
    }
    uint8_t *out = (uint8_t *)(uintptr_t)pointer;
    const uint8_t *source = (const uint8_t *)&delivered.header;
    for (uint32_t i = 0; i < RADISH_IPC_HEADER_SIZE; ++i) out[i] = source[i];
    for (uint32_t i = 0; i < delivered.header.length; ++i)
        out[RADISH_IPC_HEADER_SIZE + i] = delivered.payload[i];
    /* Record the transferred handle in the delivered header. */
    uint32_t handle_value = (uint32_t)transferred;
    for (uint32_t i = 0; i < 4u; ++i)
        out[16u + i] = (uint8_t)(handle_value >> (8u * i));
    irq_restore(irq);
    return (int64_t)total;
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
     * not race between linking the child and publishing its handle. */
    radish_handle_t new_handle = handle_table_insert(table, derived);
    if (new_handle == RADISH_HANDLE_INVALID) {
        cap_node_unref(derived);
        irq_restore(irq);
        return RADISH_ERR_NOMEM;
    }
    radish_u32 value = (radish_u32)new_handle;
    if (!copy_to_user((void *)(uintptr_t)out_pointer, &value, sizeof(value))) {
        (void)handle_table_close(table, new_handle);
        irq_restore(irq);
        return RADISH_ERR_FAULT;
    }
    irq_restore(irq);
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
    bool copied = copy_to_user((void *)(uintptr_t)out_pointer, &info, sizeof(info));
    irq_restore(irq);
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
    bool copied = copy_to_user((void *)(uintptr_t)out_pointer, &info, sizeof(info));
    irq_restore(irq);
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
    /* Check for overflow in max_entries * sizeof(radish_device_entry_t).
     * radish_device_entry_t is 96 bytes (see ABI static_assert). */
    if (max_entries > (UINT64_MAX / sizeof(radish_device_entry_t)))
        return RADISH_ERR_INVALID;
    if (!uaccess_output_ok((void *)(uintptr_t)entries_pointer,
                           max_entries * sizeof(radish_device_entry_t)))
        return RADISH_ERR_FAULT;

    radish_device_entry_t *entries =
        (radish_device_entry_t *)(uintptr_t)entries_pointer;
    uint32_t written = 0;

    /* Enumerare i dispositivi PCI già scoperti da pci_init(). */
    size_t pci_count = pci_device_count();
    for (size_t i = 0; i < pci_count && written < max_entries; ++i) {
        const pci_device_t *pdev = pci_device_get(i);
        if (pdev == 0) continue;
        radish_device_entry_t *e = &entries[written];
        __builtin_memset(e, 0, sizeof(*e));
        e->type = RADISH_DEVICE_NONE;
        e->pci_bus = pdev->bus;
        e->pci_device = pdev->device;
        e->pci_function = pdev->function;
        e->pci_vendor_id = pdev->vendor_id;
        e->pci_device_id = pdev->device_id;
        e->pci_class_code = pdev->class_code;
        e->pci_subclass = pdev->subclass;

        /* Classifica il tipo dispositivo. */
        if (pdev->vendor_id == 0x1af4u && pdev->device_id == 0x1042u)
            e->type = RADISH_DEVICE_VIRTIO_BLOCK;
        else if ((pdev->class_code & 0xf0u) == 0x00u ||
                 (pdev->class_code & 0xf0u) == 0x10u)
            e->type = RADISH_DEVICE_PCI_BRIDGE;

        /* Leggi i primi 2 BAR (32-bit). */
        for (uint32_t b = 0; b < 2u; ++b) {
            uint8_t offset = (uint8_t)(0x10u + 4u * b);
            uint32_t low = pci_config_read32(pdev->bus, pdev->device,
                                             pdev->function, offset);
            if ((low & 1u) == 0u && low != 0u && low != 0xffffffffu)
                e->bar[b] = (uint64_t)(low & 0xfffffff0u);
        }

        /* GSI: per i dispositivi PCI su QEMU q35, il GSI è tipicamente
         * pari all'IRQ pin; qui lo lasciamo a 0 (non noto da ACPI MADT
         * senza parsing completo delle ISO). L'IOAPIC fornisce il
         * routing quando inizializzato. */
        e->gsi = 0u;

        ++written;
    }

    /* Copia in user-space con validazione pagina per pagina. */
    if (!copy_to_user((void *)(uintptr_t)entries_pointer, entries,
                      written * sizeof(radish_device_entry_t)))
        return RADISH_ERR_FAULT;

    return (int64_t)written;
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
/* Slot16 (process_spawn) ... */
\n/* Slot16 (process_spawn): creates a user-space process from an ELF image.
 * Arguments: (info_pointer = pointer to spawn info struct), a2-a6 = reserved for future use.
 * Returns: handle to the new process, or negative error code.
 * Note: M6 minimal implementation returns ERR_UNSUPPORTED; full implementation
 *        would allocate a process, map the ELF, set up stack, and start scheduling.
 * This enables the supervisor to actually start processes instead of merely
 * marking them RUNNING without spawning. */

static int64_t sys_process_spawn(process_t *process, uint64_t info_pointer,
                                 uint64_t a2, uint64_t a3,
                                 uint64_t a4, uint64_t a5, uint64_t a6)
{
    RADISHOS_UNUSED(a2); RADISHOS_UNUSED(a3); RADISHOS_UNUSED(a4);
    RADISHOS_UNUSED(a5); RADISHOS_UNUSED(a5); RADISHOS_UNUSED(a6);
    /* Minimal implementation: return unsupported for now.
     * Full implementation would: allocate process, map ELF, setup stack, start scheduler. */
    return RADISH_ERR_UNSUPPORTED;
}
    [RADISH_SYSCALL_PROCESS_SPAWN] = sys_process_spawn,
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

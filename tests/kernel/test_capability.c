#include <stdbool.h>
#include <stdint.h>

#include "capability/capability.h"
#include "capability/handle_table.h"
#include "capability/object.h"
#include "drivers/device.h"
#include "debug/log.h"
#include "debug/format.h"
#include "debug/serial.h"
#include "ipc/endpoint.h"
#include "proc/elf.h"
#include "proc/process.h"
#include "proc/scheduler.h"
#include "proc/sync.h"
#include "test.h"
#include <abi/capability.h>
#include <abi/errors.h>
#include <abi/syscall.h>
#include <shared/protocol.h>

#include "test_capability.h"
#include "usermode_images.h"

extern void syscall_test_fail_ipc_copy_after(uint32_t successful_copies);

/* M5d acceptance: derived capabilities carry reduced rights only,
 * revocation invalidates the whole descendant subtree (including a
 * subtree that crossed a process boundary over IPC), and a closing
 * slot never revokes its children. */

static void test_object_type_rights(void)
{
    if (RADISH_RIGHT_MASK != 0x0fu)
        kernel_test_fail(0xd2u);

    /* ENDPOINT: only SEND, RECV and DELEGATE remain valid. */
    endpoint_t *endpoint = endpoint_create();
    if (endpoint == 0) kernel_test_fail(0xf2u);
    cap_node_t *endpoint_root = cap_node_create_root(
        &endpoint->object,
        RADISH_RIGHT_SEND | RADISH_RIGHT_RECV | RADISH_RIGHT_DELEGATE);
    if (endpoint_root == 0)
        kernel_test_fail(0xf3u);
    cap_node_t *endpoint_send = cap_node_derive(endpoint_root, RADISH_RIGHT_SEND);
    if (endpoint_send == 0)
        kernel_test_fail(0xf4u);
    if (cap_node_derive(endpoint_root, RADISH_RIGHT_QUERY) != 0)
        kernel_test_fail(0xf5u);
    if (cap_node_create_root(&endpoint->object, RADISH_RIGHT_QUERY) != 0)
        kernel_test_fail(0xf6u);

    /* DEVICE: only QUERY and DELEGATE remain valid. */
    device_object_t *device =
        device_object_create(RADISH_DEVICE_VIRTIO_BLOCK, 0u, 512u, 1024u);
    if (device == 0) kernel_test_fail(0xd3u);
    /* Device capabilities may expose QUERY/DELEGATE, never endpoint
     * SEND/RECV rights. */
    if (cap_node_create_root(&device->object, RADISH_RIGHT_SEND) != 0)
        kernel_test_fail(0xd4u);
    cap_node_t *root = cap_node_create_root(
        &device->object, RADISH_RIGHT_QUERY | RADISH_RIGHT_DELEGATE);
    if (root == 0) kernel_test_fail(0xd5u);
    cap_node_t *query = cap_node_derive(root, RADISH_RIGHT_QUERY);
    if (query == 0 || query->rights != RADISH_RIGHT_QUERY)
        kernel_test_fail(0xd6u);
    if (cap_node_derive(root, RADISH_RIGHT_SEND) != 0)
        kernel_test_fail(0xd7u);
    if (cap_node_create_root(&device->object, RADISH_RIGHT_RECV) != 0)
        kernel_test_fail(0xd8u);
    cap_node_unref(query);
    cap_node_unref(root);
    (void)kernel_object_unref(&device->object);

    /* PROCESS_MANAGER: only SPAWN and DELEGATE are valid. The numeric
     * SPAWN/SEND alias must never make a process manager an endpoint. */
    kernel_object_t process_manager;
    kernel_object_init(&process_manager, RADISH_OBJECT_PROCESS_MANAGER, 0);
    cap_node_t *pm_root = cap_node_create_root(
        &process_manager, RADISH_RIGHT_SPAWN | RADISH_RIGHT_DELEGATE);
    if (pm_root == 0) kernel_test_fail(0xe7u);
    if (pm_root->type != RADISH_OBJECT_PROCESS_MANAGER ||
        pm_root->type == RADISH_OBJECT_ENDPOINT)
        kernel_test_fail(0xe6u);
    if (cap_node_rights_check(pm_root, RADISH_RIGHT_RECV) ||
        cap_node_rights_check(pm_root, RADISH_RIGHT_QUERY))
        kernel_test_fail(0xf7u);
    cap_node_t *pm_spawn = cap_node_derive(pm_root, RADISH_RIGHT_SPAWN);
    if (pm_spawn == 0 || pm_spawn->rights != RADISH_RIGHT_SPAWN)
        kernel_test_fail(0xe8u);
    if (cap_node_derive(pm_spawn, RADISH_RIGHT_SPAWN | RADISH_RIGHT_DELEGATE) != 0)
        kernel_test_fail(0xe9u);
    if (cap_node_create_root(&process_manager,
                             RADISH_RIGHT_RECV | RADISH_RIGHT_DELEGATE) != 0)
        kernel_test_fail(0xeau);
    if (cap_node_create_root(&process_manager,
                             RADISH_RIGHT_QUERY | RADISH_RIGHT_DELEGATE) != 0)
        kernel_test_fail(0xebu);
    if (cap_node_create_root(&process_manager,
                             RADISH_RIGHT_SPAWN | RADISH_RIGHT_RECV) != 0)
        kernel_test_fail(0xecu);
    if (cap_node_create_root(&process_manager, 0x10u) != 0)
        kernel_test_fail(0xedu);
    if (pm_spawn->parent != pm_root)
        kernel_test_fail(0xeeu);
    if (cap_node_revoke(pm_root) != 2u)
        kernel_test_fail(0xefu);
    if (!pm_root->revoked || !pm_spawn->revoked)
        kernel_test_fail(0xf0u);
    if (cap_node_rights_check(pm_spawn, RADISH_RIGHT_SPAWN))
        kernel_test_fail(0xf1u);
    cap_node_unref(pm_spawn);
    cap_node_unref(pm_root);
    (void)kernel_object_unref(&process_manager);

    cap_node_unref(endpoint_send);
    cap_node_unref(endpoint_root);
    (void)kernel_object_unref(&endpoint->object);

    serial_write("RADISHOS:M5:CAP_TYPES:PASS\n");
    serial_write("RADISHOS:M6:PROCESS_MANAGER_CAP:PASS\n");
}

static void test_revocation_units(void)
{
    endpoint_t *endpoint = endpoint_create();
    if (endpoint == 0) kernel_test_fail(0xb0u);
    cap_node_t *root = cap_node_create_root(
        &endpoint->object,
        RADISH_RIGHT_SEND | RADISH_RIGHT_RECV | RADISH_RIGHT_DELEGATE);
    if (root == 0) kernel_test_fail(0xb1u);
    cap_node_t *child = cap_node_derive(root, RADISH_RIGHT_SEND | RADISH_RIGHT_DELEGATE);
    if (child == 0) kernel_test_fail(0xb2u);
    cap_node_t *grandchild = cap_node_derive(child, RADISH_RIGHT_SEND);
    if (grandchild == 0) kernel_test_fail(0xb3u);
    if (grandchild->parent != child || child->parent != root)
        kernel_test_fail(0xb4u);

    /* Closing the root's slot must NOT revoke descendants: the
     * subtree stays usable until an explicit revoke. */
    handle_table_t table;
    handle_table_init(&table);
    radish_handle_t root_handle = handle_table_insert(&table, root);
    if (root_handle == RADISH_HANDLE_INVALID) kernel_test_fail(0xb5u);
    radish_handle_t child_handle = handle_table_insert(&table, child);
    if (child_handle == RADISH_HANDLE_INVALID) kernel_test_fail(0xb6u);
    if (!handle_table_close(&table, root_handle)) kernel_test_fail(0xb7u);
    if (handle_table_lookup(&table, root_handle) != 0) kernel_test_fail(0xb8u);
    if (handle_table_lookup(&table, child_handle) != child)
        kernel_test_fail(0xb9u);

    /* Explicit revoke invalidates the whole subtree. */
    if (cap_node_revoke(root) != 3u) kernel_test_fail(0xbau);
    if (!root->revoked || !child->revoked || !grandchild->revoked)
        kernel_test_fail(0xbbu);
    if (handle_table_lookup(&table, child_handle) != 0)
        kernel_test_fail(0xbcu);
    handle_table_t revoked_table;
    handle_table_init(&revoked_table);
    if (handle_table_insert(&revoked_table, grandchild) != RADISH_HANDLE_INVALID)
        kernel_test_fail(0xd1u);
    if (cap_node_rights_check(grandchild, RADISH_RIGHT_SEND))
        kernel_test_fail(0xbdu);

    /* Teardown: close the remaining slot, drop the local grandchild
     * reference (cascades child -> root) and finally the creator's
     * object reference. */
    if (!handle_table_close(&table, child_handle)) kernel_test_fail(0xd0u);
    cap_node_unref(grandchild);
    kernel_object_unref(&endpoint->object);

    /* Exhausting the 24-bit generation retires a slot permanently,
     * rather than wrapping and aliasing a stale handle. */
    endpoint_t *wrap_endpoint = endpoint_create();
    if (wrap_endpoint == 0) kernel_test_fail(0xd8u);
    cap_node_t *wrap_cap = cap_node_create_root(
        &wrap_endpoint->object, RADISH_RIGHT_SEND | RADISH_RIGHT_DELEGATE);
    if (wrap_cap == 0) kernel_test_fail(0xd9u);
    handle_table_t wrap_table;
    handle_table_init(&wrap_table);
    if (handle_table_insert(&wrap_table, wrap_cap) != 0x101u)
        kernel_test_fail(0xdau);
    wrap_table.slots[1].generation = HANDLE_GENERATION_MASK;
    radish_handle_t last_generation =
        (radish_handle_t)((HANDLE_GENERATION_MASK << HANDLE_GENERATION_SHIFT) | 1u);
    if (!handle_table_close(&wrap_table, last_generation) ||
        !wrap_table.slots[1].retired || wrap_table.slots[1].cap != 0)
        kernel_test_fail(0xdbu);
    cap_node_t *replacement = cap_node_create_root(
        &wrap_endpoint->object, RADISH_RIGHT_SEND | RADISH_RIGHT_DELEGATE);
    if (replacement == 0) kernel_test_fail(0xdcu);
    radish_handle_t replacement_handle = handle_table_insert(&wrap_table, replacement);
    if (replacement_handle == RADISH_HANDLE_INVALID ||
        (replacement_handle & HANDLE_INDEX_MASK) == 1u)
        kernel_test_fail(0xddu);
    if (!handle_table_close(&wrap_table, replacement_handle))
        kernel_test_fail(0xdeu);
    kernel_object_unref(&wrap_endpoint->object);
    log_info("M5 capability revocation units passed");
    serial_write("RADISHOS:M5:REVOKE_UNIT:PASS\n");
}

/* Start cap_owner (grants: requests=0x101, replies=0x102,
 * secret=0x103) and cap_receiver (requests=0x101, replies=0x102).
 * The owner transfers a SEND-only descendant of the secret endpoint
 * over the request channel, then revokes the secret root after the
 * receiver's ack — the receiver must observe the descendant's
 * revocation. */
static void test_cross_process_revocation(void)
{
    endpoint_t *requests = endpoint_create();
    endpoint_t *replies = endpoint_create();
    endpoint_t *secret = endpoint_create();
    if (requests == 0 || replies == 0 || secret == 0)
        kernel_test_fail(0xbeeu);

    process_t *owner = process_create_user();
    process_t *receiver = process_create_user();
    if (owner == 0 || receiver == 0) kernel_test_fail(0xbfu);
    uint64_t owner_entry = 0, receiver_entry = 0;
    if (!process_load_elf(owner, cap_owner_elf_start,
                          (size_t)(cap_owner_elf_end - cap_owner_elf_start),
                          &owner_entry))
        kernel_test_fail(0xc0u);
    if (!process_load_elf(receiver, cap_receiver_elf_start,
                          (size_t)(cap_receiver_elf_end - cap_receiver_elf_start),
                          &receiver_entry))
        kernel_test_fail(0xc1u);
    uint64_t owner_stack = process_map_anonymous(
        owner, RADISH_USER_STACK_TOP - RADISH_USER_STACK_SIZE,
        (uint32_t)(RADISH_USER_STACK_SIZE / 4096u),
        RADISH_MEM_READ | RADISH_MEM_WRITE);
    if (owner_stack != RADISH_USER_STACK_TOP - RADISH_USER_STACK_SIZE)
        kernel_test_fail(0xc2u);
    uint64_t receiver_stack = process_map_anonymous(
        receiver, RADISH_USER_STACK_TOP - RADISH_USER_STACK_SIZE,
        (uint32_t)(RADISH_USER_STACK_SIZE / 4096u),
        RADISH_MEM_READ | RADISH_MEM_WRITE);
    if (receiver_stack != RADISH_USER_STACK_TOP - RADISH_USER_STACK_SIZE)
        kernel_test_fail(0xc3u);
    if (!process_set_image(owner, owner_entry, RADISH_USER_STACK_TOP))
        kernel_test_fail(0xc4u);
    if (!process_set_image(receiver, receiver_entry, RADISH_USER_STACK_TOP))
        kernel_test_fail(0xc5u);

    /* Grant order fixes the bootstrap handles: requests=0x101 and
     * replies=0x102 for both, secret=0x103 for the owner only. */
    if (!process_grant_capability(owner, &requests->object,
                                  RADISH_RIGHT_SEND | RADISH_RIGHT_RECV |
                                      RADISH_RIGHT_DELEGATE))
        kernel_test_fail(0xc6u);
    if (!process_grant_capability(owner, &replies->object,
                                  RADISH_RIGHT_SEND | RADISH_RIGHT_RECV |
                                      RADISH_RIGHT_DELEGATE))
        kernel_test_fail(0xd1u);
    if (!process_grant_capability(owner, &secret->object,
                                  RADISH_RIGHT_SEND | RADISH_RIGHT_RECV |
                                      RADISH_RIGHT_DELEGATE))
        kernel_test_fail(0xc7u);
    if (!process_grant_capability(receiver, &requests->object,
                                  RADISH_RIGHT_SEND | RADISH_RIGHT_RECV |
                                      RADISH_RIGHT_DELEGATE))
        kernel_test_fail(0xc8u);
    if (!process_grant_capability(receiver, &replies->object,
                                  RADISH_RIGHT_SEND | RADISH_RIGHT_RECV |
                                      RADISH_RIGHT_DELEGATE))
        kernel_test_fail(0xd2u);

    syscall_test_fail_ipc_copy_after(1u);
    if (!process_start(owner)) kernel_test_fail(0xc9u);
    if (!process_start(receiver)) kernel_test_fail(0xcau);

    /* Both programs use bounded polls, so each always exits; check
     * each immediately to fail fast. */
    int64_t owner_code = -1, receiver_code = -1;
    process_reason_t owner_reason = PROCESS_REASON_NONE;
    process_reason_t receiver_reason = PROCESS_REASON_NONE;
    if (!process_wait_exit(owner, &owner_code, &owner_reason))
        kernel_test_fail(0xcbu);
    if (owner_code != 0 || owner_reason != PROCESS_REASON_EXIT)
        kernel_test_fail(0xcdu);
    if (!process_wait_exit(receiver, &receiver_code, &receiver_reason))
        kernel_test_fail(0xccu);
    if (receiver_code != 0 || receiver_reason != PROCESS_REASON_EXIT)
        kernel_test_fail(0xceu);
    if (!process_destroy(owner) || !process_destroy(receiver))
        kernel_test_fail(0xcfu);

    kernel_object_unref(&requests->object);
    kernel_object_unref(&replies->object);
    kernel_object_unref(&secret->object);
    log_info("M5 cross-process capability transfer/revocation passed");
    serial_write("RADISHOS:M5:CAP_XPROC:PASS\n");
    serial_write("RADISHOS:M5:REVOKE_XPROC:PASS\n");
    serial_write("RADISHOS:M6:IPC_CAP_PID:PASS\n");
    serial_write("RADISHOS:M6:IPC_HANDLE_ROLLBACK:PASS\n");
}

/* Reservation primitives: a reserved slot must be invisible to normal
 * lookup, insert must skip it, commit must publish it, abort must
 * invalidate the handle value and never reuse it, and commit with a
 * revoked capability must fail. */
static void test_handle_reservation_units(void)
{
    endpoint_t *endpoint = endpoint_create();
    if (endpoint == 0) kernel_test_fail(0xe0u);
    cap_node_t *cap = cap_node_create_root(
        &endpoint->object, RADISH_RIGHT_SEND | RADISH_RIGHT_DELEGATE);
    if (cap == 0) kernel_test_fail(0xe1u);
    handle_table_t table;
    handle_table_init(&table);

    radish_handle_t reserved = RADISH_HANDLE_INVALID;
    if (!handle_table_reserve(&table, &reserved)) kernel_test_fail(0xe2u);
    if (handle_table_lookup(&table, reserved) != 0) kernel_test_fail(0xe3u);
    if (handle_table_lookup_raw(&table, reserved) != 0) kernel_test_fail(0xe4u);

    /* A normal insert must not take the reserved slot. */
    cap_node_t *other = cap_node_create_root(&endpoint->object, RADISH_RIGHT_SEND);
    if (other == 0) kernel_test_fail(0xe5u);
    radish_handle_t other_handle = handle_table_insert(&table, other);
    if (other_handle == RADISH_HANDLE_INVALID || other_handle == reserved)
        kernel_test_fail(0xe6u);
    if (handle_table_lookup(&table, reserved) != 0) kernel_test_fail(0xe7u);

    /* Commit publishes the reserved handle and transfers the reference. */
    if (!handle_table_commit_reservation(&table, reserved, cap))
        kernel_test_fail(0xe8u);
    if (handle_table_lookup(&table, reserved) != cap) kernel_test_fail(0xe9u);

    /* Abort invalidates the handle value and the slot gets a new
     * generation, so a later insert cannot reuse the same value. */
    radish_handle_t aborted = RADISH_HANDLE_INVALID;
    if (!handle_table_reserve(&table, &aborted)) kernel_test_fail(0xeau);
    handle_table_abort_reservation(&table, aborted);
    if (handle_table_lookup(&table, aborted) != 0) kernel_test_fail(0xebu);
    cap_node_t *replacement = cap_node_create_root(&endpoint->object, RADISH_RIGHT_SEND);
    if (replacement == 0) kernel_test_fail(0xecu);
    radish_handle_t replacement_handle = handle_table_insert(&table, replacement);
    if (replacement_handle == RADISH_HANDLE_INVALID || replacement_handle == aborted)
        kernel_test_fail(0xedU);

    /* Commit with a revoked capability fails; the reservation remains
     * abortable and the handle never becomes resolvable. */
    radish_handle_t revoked_reserved = RADISH_HANDLE_INVALID;
    if (!handle_table_reserve(&table, &revoked_reserved)) kernel_test_fail(0xefu);
    if (cap_node_revoke(cap) != 1u) kernel_test_fail(0xf0u);
    if (handle_table_commit_reservation(&table, revoked_reserved, cap))
        kernel_test_fail(0xf1u);
    handle_table_abort_reservation(&table, revoked_reserved);
    if (handle_table_lookup(&table, revoked_reserved) != 0) kernel_test_fail(0xf2u);

    /* Teardown: the slots own the references passed to insert/commit. */
    handle_table_close(&table, reserved);
    handle_table_close(&table, other_handle);
    handle_table_close(&table, replacement_handle);
    kernel_object_unref(&endpoint->object);
    serial_write("RADISHOS:M6:HANDLE_RESERVE_UNIT:PASS\n");
}

void kernel_capability_test_run(void)
{
    log_info("M5 capability tests begin");
    test_object_type_rights();
    test_revocation_units();
    test_handle_reservation_units();
    test_cross_process_revocation();
    log_info("M5 capability tests passed");
}

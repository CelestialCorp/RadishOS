#ifndef RADISHOS_KERNEL_CAPABILITY_HANDLE_TABLE_H
#define RADISHOS_KERNEL_CAPABILITY_HANDLE_TABLE_H

#include <stdbool.h>
#include <stdint.h>
#include "capability.h"
#include <abi/types.h>

/* Process-local handle table (ADR 0004). A handle value encodes the
 * slot index in bits [7:0] and a generation counter in bits [31:8],
 * so stale or fabricated values never resolve to a live authority.
 * Slot0 is reserved so handle 0 is always invalid. */

#define HANDLE_TABLE_SLOTS 64u
#define HANDLE_INDEX_MASK 0xffu
#define HANDLE_GENERATION_SHIFT 8u
#define HANDLE_GENERATION_MASK (UINT32_MAX >> HANDLE_GENERATION_SHIFT)

typedef struct handle_slot {
    cap_node_t *cap; /* null when free */
    uint32_t generation;
    bool retired; /* generation exhausted; never reuse this slot */
} handle_slot_t;

typedef struct handle_table {
    handle_slot_t slots[HANDLE_TABLE_SLOTS];
} handle_table_t;

void handle_table_init(handle_table_t *table);
/* Insert `cap` (transfers one reference) and return its handle, or
 * RADISH_HANDLE_INVALID when full. */
radish_handle_t handle_table_insert(handle_table_t *table, cap_node_t *cap);
/* Resolve a handle: null when unknown, stale or revoked. */
cap_node_t *handle_table_lookup(handle_table_t *table, radish_handle_t handle);
/* Resolve ignoring the revoked flag (cap_query reporting only). */
cap_node_t *handle_table_lookup_raw(handle_table_t *table, radish_handle_t handle);
/* Is there at least one free slot? */
bool handle_table_has_slot(const handle_table_t *table);
/* Resolve and require `rights`; null when missing rights. */
cap_node_t *handle_table_lookup_rights(handle_table_t *table, radish_handle_t handle,
                                       uint32_t rights);
/* Close a handle: drops the slot's reference and bumps the
 * generation or retires the slot if its counter is exhausted. */
bool handle_table_close(handle_table_t *table, radish_handle_t handle);
/* Remove a handle while transferring its reference to the caller. */
cap_node_t *handle_table_take(handle_table_t *table, radish_handle_t handle);
/* Revoke the capability behind a handle: marks the subtree revoked
 * and invalidates this slot immediately. */
bool handle_table_revoke(handle_table_t *table, radish_handle_t handle);
/* Replace the slot's capability with `cap` (used by transfer);
 * transfers the reference. */
bool handle_table_replace(handle_table_t *table, radish_handle_t handle,
                          cap_node_t *cap);

#endif /* RADISHOS_KERNEL_CAPABILITY_HANDLE_TABLE_H */

#include "handle_table.h"

static uint32_t slot_index(radish_handle_t handle)
{
    return (uint32_t)(handle & HANDLE_INDEX_MASK);
}

static bool generation_match(const handle_slot_t *slot, radish_handle_t handle)
{
    uint32_t generation = (uint32_t)(handle >> HANDLE_GENERATION_SHIFT);
    return generation != 0u && generation == slot->generation;
}

void handle_table_init(handle_table_t *table)
{
    if (table == 0) return;
    for (uint32_t i = 0; i < HANDLE_TABLE_SLOTS; ++i) {
        table->slots[i].cap = 0;
        table->slots[i].generation = 0;
    }
}

radish_handle_t handle_table_insert(handle_table_t *table, cap_node_t *cap)
{
    if (table == 0 || cap == 0) return RADISH_HANDLE_INVALID;
    for (uint32_t i = 1u; i < HANDLE_TABLE_SLOTS; ++i) {
        handle_slot_t *slot = &table->slots[i];
        if (slot->cap != 0) continue;
        if (slot->generation == 0u) slot->generation = 1u;
        slot->cap = cap;
        return (radish_handle_t)((slot->generation << HANDLE_GENERATION_SHIFT) | i);
    }
    return RADISH_HANDLE_INVALID;
}

cap_node_t *handle_table_lookup(handle_table_t *table, radish_handle_t handle)
{
    if (table == 0 || handle == RADISH_HANDLE_INVALID) return 0;
    uint32_t index = slot_index(handle);
    if (index == 0u || index >= HANDLE_TABLE_SLOTS) return 0;
    handle_slot_t *slot = &table->slots[index];
    if (slot->cap == 0 || !generation_match(slot, handle)) return 0;
    if (slot->cap->revoked) return 0;
    return slot->cap;
}

cap_node_t *handle_table_lookup_raw(handle_table_t *table, radish_handle_t handle)
{
    if (table == 0 || handle == RADISH_HANDLE_INVALID) return 0;
    uint32_t index = slot_index(handle);
    if (index == 0u || index >= HANDLE_TABLE_SLOTS) return 0;
    handle_slot_t *slot = &table->slots[index];
    if (slot->cap == 0 || !generation_match(slot, handle)) return 0;
    return slot->cap;
}

bool handle_table_has_slot(const handle_table_t *table)
{
    if (table == 0) return false;
    for (uint32_t i = 1u; i < HANDLE_TABLE_SLOTS; ++i)
        if (table->slots[i].cap == 0) return true;
    return false;
}

cap_node_t *handle_table_lookup_rights(handle_table_t *table, radish_handle_t handle,
                                       uint32_t rights)
{
    cap_node_t *cap = handle_table_lookup(table, handle);
    if (cap == 0) return 0;
    return cap_node_rights_check(cap, rights) ? cap : 0;
}

static void bump_generation(handle_slot_t *slot)
{
    slot->generation = (slot->generation == 0u) ? 1u : slot->generation + 1u;
    if (slot->generation == 0u) slot->generation = 1u;
}

bool handle_table_close(handle_table_t *table, radish_handle_t handle)
{
    if (table == 0 || handle == RADISH_HANDLE_INVALID) return false;
    uint32_t index = slot_index(handle);
    if (index == 0u || index >= HANDLE_TABLE_SLOTS) return false;
    handle_slot_t *slot = &table->slots[index];
    if (slot->cap == 0 || !generation_match(slot, handle)) return false;
    cap_node_t *cap = slot->cap;
    slot->cap = 0;
    bump_generation(slot);
    cap_node_unref(cap);
    return true;
}

bool handle_table_revoke(handle_table_t *table, radish_handle_t handle)
{
    if (table == 0 || handle == RADISH_HANDLE_INVALID) return false;
    uint32_t index = slot_index(handle);
    if (index == 0u || index >= HANDLE_TABLE_SLOTS) return false;
    handle_slot_t *slot = &table->slots[index];
    if (slot->cap == 0 || !generation_match(slot, handle)) return false;
    cap_node_t *cap = slot->cap;
    (void)cap_node_revoke(cap);
    /* The revoking slot becomes stale immediately; other holders of
     * descendant nodes observe revocation at lookup time. */
    slot->cap = 0;
    bump_generation(slot);
    cap_node_unref(cap);
    return true;
}

bool handle_table_replace(handle_table_t *table, radish_handle_t handle,
                          cap_node_t *cap)
{
    if (table == 0 || cap == 0 || handle == RADISH_HANDLE_INVALID) return false;
    uint32_t index = slot_index(handle);
    if (index == 0u || index >= HANDLE_TABLE_SLOTS) return false;
    handle_slot_t *slot = &table->slots[index];
    if (slot->cap == 0 || !generation_match(slot, handle)) return false;
    cap_node_t *old = slot->cap;
    slot->cap = cap;
    cap_node_unref(old);
    return true;
}

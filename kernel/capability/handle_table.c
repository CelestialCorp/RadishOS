#include "handle_table.h"
#include "proc/sync.h"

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
        table->slots[i].retired = false;
        table->slots[i].reserved = false;
    }
}

radish_handle_t handle_table_insert(handle_table_t *table, cap_node_t *cap)
{
    irq_flags_t irq = irq_save();
    if (table == 0 || cap == 0 || cap->revoked) {
        irq_restore(irq);
        return RADISH_HANDLE_INVALID;
    }
    for (uint32_t i = 1u; i < HANDLE_TABLE_SLOTS; ++i) {
        handle_slot_t *slot = &table->slots[i];
        if (slot->cap != 0 || slot->retired || slot->reserved) continue;
        if (slot->generation == 0u) slot->generation = 1u;
        slot->cap = cap;
        radish_handle_t handle =
            (radish_handle_t)((slot->generation << HANDLE_GENERATION_SHIFT) | i);
        irq_restore(irq);
        return handle;
    }
    irq_restore(irq);
    return RADISH_HANDLE_INVALID;
}

static void bump_generation(handle_slot_t *slot);

bool handle_table_reserve(handle_table_t *table, radish_handle_t *out_handle)
{
    irq_flags_t irq = irq_save();
    bool ok = false;
    if (table != 0 && out_handle != 0) {
        for (uint32_t i = 1u; i < HANDLE_TABLE_SLOTS; ++i) {
            handle_slot_t *slot = &table->slots[i];
            if (slot->cap != 0 || slot->retired || slot->reserved) continue;
            bump_generation(slot);
            if (slot->retired) continue;
            slot->reserved = true;
            slot->cap = 0;
            *out_handle =
                (radish_handle_t)((slot->generation << HANDLE_GENERATION_SHIFT) | i);
            ok = true;
            break;
        }
    }
    irq_restore(irq);
    return ok;
}

bool handle_table_commit_reservation(handle_table_t *table, radish_handle_t reserved,
                                     cap_node_t *cap)
{
    irq_flags_t irq = irq_save();
    bool ok = false;
    if (table != 0 && cap != 0 && !cap->revoked && reserved != RADISH_HANDLE_INVALID) {
        uint32_t index = slot_index(reserved);
        if (index != 0u && index < HANDLE_TABLE_SLOTS) {
            handle_slot_t *slot = &table->slots[index];
            if (slot->cap == 0 && slot->reserved && !slot->retired &&
                generation_match(slot, reserved)) {
                slot->cap = cap;
                slot->reserved = false;
                ok = true;
            }
        }
    }
    irq_restore(irq);
    return ok;
}

void handle_table_abort_reservation(handle_table_t *table, radish_handle_t reserved)
{
    irq_flags_t irq = irq_save();
    if (table != 0 && reserved != RADISH_HANDLE_INVALID) {
        uint32_t index = slot_index(reserved);
        if (index != 0u && index < HANDLE_TABLE_SLOTS) {
            handle_slot_t *slot = &table->slots[index];
            if (slot->cap == 0 && slot->reserved && !slot->retired &&
                generation_match(slot, reserved)) {
                slot->reserved = false;
                slot->cap = 0;
                bump_generation(slot);
            }
        }
    }
    irq_restore(irq);
}

cap_node_t *handle_table_lookup(handle_table_t *table, radish_handle_t handle)
{
    irq_flags_t irq = irq_save();
    if (table == 0 || handle == RADISH_HANDLE_INVALID) {
        irq_restore(irq);
        return 0;
    }
    uint32_t index = slot_index(handle);
    if (index == 0u || index >= HANDLE_TABLE_SLOTS) {
        irq_restore(irq);
        return 0;
    }
    handle_slot_t *slot = &table->slots[index];
    cap_node_t *cap = slot->cap;
    if (cap == 0 || slot->retired || slot->reserved || !generation_match(slot, handle) || cap->revoked) cap = 0;
    irq_restore(irq);
    return cap;
}

cap_node_t *handle_table_lookup_raw(handle_table_t *table, radish_handle_t handle)
{
    irq_flags_t irq = irq_save();
    if (table == 0 || handle == RADISH_HANDLE_INVALID) {
        irq_restore(irq);
        return 0;
    }
    uint32_t index = slot_index(handle);
    if (index == 0u || index >= HANDLE_TABLE_SLOTS) {
        irq_restore(irq);
        return 0;
    }
    handle_slot_t *slot = &table->slots[index];
    cap_node_t *cap = slot->cap;
    if (cap == 0 || slot->retired || slot->reserved || !generation_match(slot, handle)) cap = 0;
    irq_restore(irq);
    return cap;
}

bool handle_table_has_slot(const handle_table_t *table)
{
    irq_flags_t irq = irq_save();
    if (table == 0) {
        irq_restore(irq);
        return false;
    }
    bool available = false;
    for (uint32_t i = 1u; i < HANDLE_TABLE_SLOTS; ++i) {
        if (table->slots[i].cap == 0 && !table->slots[i].retired &&
            !table->slots[i].reserved) {
            available = true;
            break;
        }
    }
    irq_restore(irq);
    return available;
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
    if (slot->generation >= HANDLE_GENERATION_MASK) {
        slot->retired = true;
        return;
    }
    slot->generation = (slot->generation == 0u) ? 1u : slot->generation + 1u;
}

bool handle_table_close(handle_table_t *table, radish_handle_t handle)
{
    irq_flags_t irq = irq_save();
    if (table == 0 || handle == RADISH_HANDLE_INVALID) {
        irq_restore(irq);
        return false;
    }
    uint32_t index = slot_index(handle);
    if (index == 0u || index >= HANDLE_TABLE_SLOTS) {
        irq_restore(irq);
        return false;
    }
    handle_slot_t *slot = &table->slots[index];
    if (slot->cap == 0 || slot->retired || !generation_match(slot, handle)) {
        irq_restore(irq);
        return false;
    }
    cap_node_t *cap = slot->cap;
    slot->cap = 0;
    bump_generation(slot);
    cap_node_unref(cap);
    irq_restore(irq);
    return true;
}

bool handle_table_revoke(handle_table_t *table, radish_handle_t handle)
{
    irq_flags_t irq = irq_save();
    if (table == 0 || handle == RADISH_HANDLE_INVALID) {
        irq_restore(irq);
        return false;
    }
    uint32_t index = slot_index(handle);
    if (index == 0u || index >= HANDLE_TABLE_SLOTS) {
        irq_restore(irq);
        return false;
    }
    handle_slot_t *slot = &table->slots[index];
    if (slot->cap == 0 || slot->retired || !generation_match(slot, handle)) {
        irq_restore(irq);
        return false;
    }
    cap_node_t *cap = slot->cap;
    (void)cap_node_revoke(cap);
    /* The revoking slot becomes stale immediately; other holders of
     * descendant nodes observe revocation at lookup time. */
    slot->cap = 0;
    bump_generation(slot);
    cap_node_unref(cap);
    irq_restore(irq);
    return true;
}

bool handle_table_replace(handle_table_t *table, radish_handle_t handle,
                          cap_node_t *cap)
{
    irq_flags_t irq = irq_save();
    if (table == 0 || cap == 0 || cap->revoked || handle == RADISH_HANDLE_INVALID) {
        irq_restore(irq);
        return false;
    }
    uint32_t index = slot_index(handle);
    if (index == 0u || index >= HANDLE_TABLE_SLOTS) {
        irq_restore(irq);
        return false;
    }
    handle_slot_t *slot = &table->slots[index];
    if (slot->cap == 0 || !generation_match(slot, handle)) {
        irq_restore(irq);
        return false;
    }
    cap_node_t *old = slot->cap;
    slot->cap = cap;
    cap_node_unref(old);
    irq_restore(irq);
    return true;
}

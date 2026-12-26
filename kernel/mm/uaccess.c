#include "uaccess.h"
#include "arch/x86_64/memory/paging.h"
#include "proc/sync.h"
#include <kernel/limits.h>

#define USER_HALF_LIMIT UINT64_C(0x0000800000000000)

static bool canonical_user(uint64_t value)
{
    return value < USER_HALF_LIMIT && (value >> 48) == 0u;
}

bool uaccess_range_ok(const void *user_pointer, size_t length)
{
    uint64_t start = (uint64_t)(uintptr_t)user_pointer;
    if (length == 0u) return true;
    if (start == 0u) return false;
    if (start > UINT64_MAX - (uint64_t)length) return false;
    uint64_t end = start + (uint64_t)length;
    if (!canonical_user(start) || !canonical_user(end - 1u)) return false;
    return true;
}

/* Walk every page of the range in the current address space. The
 * caller has already validated the arithmetic of the range. */
static bool range_pages_ok(uint64_t start, uint64_t length, bool writable)
{
    uint64_t *root = x86_paging_current_root();
    if (root == 0) return false;
    uint64_t end = start + length;
    for (uint64_t page = start & ~(uint64_t)(KERNEL_PAGE_SIZE - 1u);
         page < end; page += KERNEL_PAGE_SIZE) {
        uint64_t physical = 0, flags = 0;
        if (!x86_paging_translate_in_root(root, page, &physical, &flags))
            return false;
        if ((flags & X86_PAGE_USER) == 0) return false;
        if (writable && (flags & X86_PAGE_WRITE) == 0) return false;
    }
    return true;
}

bool uaccess_input_ok(const void *user_pointer, size_t length)
{
    if (!uaccess_range_ok(user_pointer, length)) return false;
    if (length == 0u) return true;
    irq_flags_t flags = irq_save();
    bool ok = range_pages_ok((uint64_t)(uintptr_t)user_pointer, (uint64_t)length, false);
    irq_restore(flags);
    return ok;
}

bool uaccess_output_ok(void *user_pointer, size_t length)
{
    if (!uaccess_range_ok(user_pointer, length)) return false;
    if (length == 0u) return true;
    irq_flags_t flags = irq_save();
    bool ok = range_pages_ok((uint64_t)(uintptr_t)user_pointer, (uint64_t)length, true);
    irq_restore(flags);
    return ok;
}

bool copy_from_user(void *destination, const void *user_source, size_t length)
{
    if (destination == 0) return false;
    if (length == 0u) return true;
    if (!uaccess_range_ok(user_source, length)) return false;
    irq_flags_t flags = irq_save();
    uint64_t start = (uint64_t)(uintptr_t)user_source;
    bool ok = range_pages_ok(start, (uint64_t)length, false);
    if (ok) {
        const uint8_t *source = (const uint8_t *)user_source;
        uint8_t *out = (uint8_t *)destination;
        for (size_t i = 0; i < length; ++i) out[i] = source[i];
    }
    irq_restore(flags);
    return ok;
}

bool copy_to_user(void *user_destination, const void *source, size_t length)
{
    if (source == 0) return false;
    if (length == 0u) return true;
    if (!uaccess_range_ok(user_destination, length)) return false;
    irq_flags_t flags = irq_save();
    uint64_t start = (uint64_t)(uintptr_t)user_destination;
    bool ok = range_pages_ok(start, (uint64_t)length, true);
    if (ok) {
        const uint8_t *in = (const uint8_t *)source;
        uint8_t *out = (uint8_t *)user_destination;
        for (size_t i = 0; i < length; ++i) out[i] = in[i];
    }
    irq_restore(flags);
    return ok;
}

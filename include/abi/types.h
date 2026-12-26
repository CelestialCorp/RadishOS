#ifndef RADISHOS_ABI_TYPES_H
#define RADISHOS_ABI_TYPES_H

/* RadishOS native ABI v1 — fixed-width shared types.
 * Included by kernel and userland; must stay freestanding and
 * independent of any kernel-private header. */

#include <stdint.h>
#include <stddef.h>

typedef uint8_t radish_u8;
typedef uint16_t radish_u16;
typedef uint32_t radish_u32;
typedef uint64_t radish_u64;
typedef int8_t radish_i8;
typedef int16_t radish_i16;
typedef int32_t radish_i32;
typedef int64_t radish_i64;

/* Handle values are process-local opaque identifiers, never pointers. */
typedef radish_u32 radish_handle_t;

/* Signed syscall result: >= 0 success value, < 0 = -RADISH_ERR_*. */
typedef radish_i64 radish_result_t;

#define RADISH_HANDLE_INVALID ((radish_handle_t)0u)

#define RADISH_ABI_STATIC_ASSERT(cond, name) \
    typedef char radish_static_assert_##name[(cond) ? 1 : -1]

#endif /* RADISHOS_ABI_TYPES_H */

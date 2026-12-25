#ifndef RADISHOS_ABI_CAPABILITY_H
#define RADISHOS_ABI_CAPABILITY_H

/* RadishOS ABI v1 — typed capabilities (ADR 0004).
 *
 * Handles are process-local slot+generation values, never kernel
 * pointers or global ids. Rights are explicit per-type bitmasks;
 * unknown bits are rejected. Derivation may only produce a strict
 * subset of the source rights. Revocation invalidates the capability
 * and its whole derivation subtree; revoked capabilities can never
 * become valid again (generation bump + revoked flag). */

#include <abi/types.h>

/* Object types reachable through capabilities. */
#define RADISH_OBJECT_NONE 0u
#define RADISH_OBJECT_ENDPOINT 1u
#define RADISH_OBJECT_DEVICE 2u
#define RADISH_OBJECT_PROCESS_MANAGER 3u

/* Rights bits. Usage per object type:
 *   ENDPOINT: SEND, RECV, DELEGATE
 *   DEVICE:   QUERY, DELEGATE
 *   PROCESS_MANAGER: SPAWN, DELEGATE
 * Unknown bits (outside RADISH_RIGHT_MASK) are rejected.
 *
 * SPAWN and SEND share bit 0x1. The bit is interpreted according to
 * the object type: on PROCESS_MANAGER it is SPAWN, on ENDPOINT it is
 * SEND. This is not a second SEND right and does not change endpoint
 * semantics. PROCESS_MANAGER capabilities can only be created by the
 * kernel as trusted bootstrap or service-management objects.
 *
 * MMIO/IRQ/DMA device rights are not capability rights: they are
 * validated by the kernel through dedicated syscall paths when a
 * device manager requests them on behalf of a driver. They are not
 * derivable via cap_derive and do not extend RADISH_RIGHT_MASK, so
 * existing M5 capability tests remain valid. */
#define RADISH_RIGHT_SEND 0x1u
#define RADISH_RIGHT_RECV 0x2u
#define RADISH_RIGHT_QUERY 0x4u
#define RADISH_RIGHT_DELEGATE 0x8u
#define RADISH_RIGHT_SPAWN RADISH_RIGHT_SEND
#define RADISH_RIGHT_MASK 0xful

/* Device privilege bits (kernel-internal, not capability rights). */
#define RADISH_DEV_RIGHT_MMIO 0x10u
#define RADISH_DEV_RIGHT_IRQ 0x20u
#define RADISH_DEV_RIGHT_DMA 0x40u

/* cap_query state flags */
#define RADISH_CAP_STATE_VALID 0x1u
#define RADISH_CAP_STATE_REVOKED 0x2u

typedef struct radish_cap_info {
    radish_u32 type;     /* RADISH_OBJECT_* */
    radish_u32 rights;   /* rights of this capability */
    radish_u32 state;    /* RADISH_CAP_STATE_* */
    radish_u32 reserved; /* must be 0 */
} radish_cap_info_t;

RADISH_ABI_STATIC_ASSERT(sizeof(radish_cap_info_t) == 16, cap_info);

#endif /* RADISHOS_ABI_CAPABILITY_H */

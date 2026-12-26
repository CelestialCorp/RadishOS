#ifndef RADISHOS_ABI_IPC_H
#define RADISHOS_ABI_IPC_H

/* RadishOS ABI v1 — synchronous endpoint IPC (ADR 0005).
 *
 * A message is a fixed24-byte header followed by `length` payload
 * bytes, all copied through uaccess. The kernel validates version,
 * length consistency, total size and reserved fields before queueing.
 *
 * Capability transfer is explicit: the sender passes a local handle
 * plus a requested rights mask; the kernel checks DELEGATE on that
 * capability, installs a derived (rights-reduced) capability in the
 * receiver's handle table, and records it in cap_handle of the
 * received header — atomically with the message. */

#include <abi/types.h>

#define RADISH_IPC_VERSION 1u

#define RADISH_IPC_HEADER_SIZE 24u
/* Maximum user payload carried by one IPC message (ABI constant). */
#define RADISH_IPC_PAYLOAD_MAX 256u
/* Fixed number of queued messages per endpoint (ABI constant). */
#define RADISH_IPC_QUEUE_DEPTH 8u

typedef struct radish_ipc_header {
    radish_u16 version;    /* RADISH_IPC_VERSION */
    radish_u16 type;       /* caller-defined message type */
    radish_u32 length;     /* payload bytes after the header */
    radish_u64 request_id; /* caller-defined correlation id */
    radish_u32 cap_handle; /* kernel-filled on receive; 0 = no capability */
    radish_u32 flags;      /* reserved, must be 0 on send */
} radish_ipc_header_t;

RADISH_ABI_STATIC_ASSERT(sizeof(radish_ipc_header_t) == RADISH_IPC_HEADER_SIZE,
                         ipc_header);

#endif /* RADISHOS_ABI_IPC_H */

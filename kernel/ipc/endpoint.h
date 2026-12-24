#ifndef RADISHOS_KERNEL_IPC_ENDPOINT_H
#define RADISHOS_KERNEL_IPC_ENDPOINT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "capability/object.h"
#include "capability/capability.h"
#include "proc/wait.h"
#include <abi/ipc.h>
#include <abi/capability.h>

/* Synchronous bounded endpoint (ADR 0005): one FIFO queue of fixed
 * capacity, SEND right to enqueue, RECV right to dequeue, explicit
 * atomic capability transfer bound to a message. Blocking uses the M4
 * wait queues with predicate recheck under masked interrupts. */

typedef struct endpoint_message {
    radish_ipc_header_t header;
    cap_node_t *capability; /* transferred capability, null = none */
    uint8_t payload[RADISH_IPC_PAYLOAD_MAX];
} endpoint_message_t;

typedef struct endpoint {
    kernel_object_t object;
    endpoint_message_t queue[RADISH_IPC_QUEUE_DEPTH];
    uint32_t head;
    uint32_t count;
    bool closed;
    wait_queue_t senders;
    wait_queue_t receivers;
} endpoint_t;

endpoint_t *endpoint_create(void);
/* Validate a send buffer header (size consistency, version, flags). */
bool endpoint_header_valid(const radish_ipc_header_t *header, size_t total);

#endif /* RADISHOS_KERNEL_IPC_ENDPOINT_H */

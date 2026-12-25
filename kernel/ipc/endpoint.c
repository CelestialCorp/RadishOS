#include "endpoint.h"
#include "mm/heap.h"
#include "proc/sync.h"

static void endpoint_close_locked(endpoint_t *endpoint)
{
    if (endpoint->closed) return;
    endpoint->closed = true;
    if (!endpoint->receive_reserved) {
        /* Drop any capabilities still riding queued messages. */
        for (uint32_t i = 0; i < RADISH_IPC_QUEUE_DEPTH; ++i) {
            endpoint_message_t *message =
                &endpoint->queue[(endpoint->head + i) % RADISH_IPC_QUEUE_DEPTH];
            if (message->capability != 0) {
                cap_node_unref(message->capability);
                message->capability = 0;
            }
        }
        endpoint->count = 0;
    }
    (void)wait_queue_wake_all(&endpoint->senders);
    (void)wait_queue_wake_all(&endpoint->receivers);
}

void endpoint_close(endpoint_t *endpoint)
{
    if (endpoint == 0) return;
    irq_flags_t flags = irq_save();
    endpoint_close_locked(endpoint);
    irq_restore(flags);
}

static void endpoint_release(kernel_object_t *object)
{
    endpoint_t *endpoint = (endpoint_t *)object;
    irq_flags_t flags = irq_save();
    endpoint_close_locked(endpoint);
    irq_restore(flags);
    (void)heap_free(endpoint);
}

endpoint_t *endpoint_create(void)
{
    endpoint_t *endpoint = (endpoint_t *)heap_calloc(1, sizeof(*endpoint));
    if (endpoint == 0) return 0;
    kernel_object_init(&endpoint->object, RADISH_OBJECT_ENDPOINT, endpoint_release);
    wait_queue_init(&endpoint->senders);
    wait_queue_init(&endpoint->receivers);
    endpoint->head = 0;
    endpoint->count = 0;
    endpoint->closed = false;
    endpoint->receive_reserved = false;
    return endpoint;
}

bool endpoint_header_valid(const radish_ipc_header_t *header, size_t total)
{
    if (header == 0 || total < RADISH_IPC_HEADER_SIZE) return false;
    if (header->version != RADISH_IPC_VERSION) return false;
    if (header->flags != 0u) return false;
    if ((size_t)header->length > RADISH_IPC_PAYLOAD_MAX) return false;
    if ((size_t)header->length != total - RADISH_IPC_HEADER_SIZE) return false;
    return true;
}

bool endpoint_enqueue(endpoint_t *endpoint, const endpoint_message_t *message)
{
    if (endpoint == 0 || message == 0) return false;
    irq_flags_t flags = irq_save();
    bool ok = false;
    if (!endpoint->closed && endpoint->count < RADISH_IPC_QUEUE_DEPTH) {
        uint32_t slot = (endpoint->head + endpoint->count) % RADISH_IPC_QUEUE_DEPTH;
        endpoint->queue[slot] = *message;
        ++endpoint->count;
        (void)wait_queue_wake_one_locked(&endpoint->receivers);
        ok = true;
    }
    irq_restore(flags);
    return ok;
}

bool endpoint_dequeue(endpoint_t *endpoint, endpoint_message_t *out)
{
    if (endpoint == 0 || out == 0) return false;
    irq_flags_t flags = irq_save();
    bool ok = false;
    if (!endpoint->closed && !endpoint->receive_reserved && endpoint->count != 0u) {
        *out = endpoint->queue[endpoint->head];
        endpoint->queue[endpoint->head].capability = 0;
        endpoint->head = (endpoint->head + 1u) % RADISH_IPC_QUEUE_DEPTH;
        --endpoint->count;
        (void)wait_queue_wake_one_locked(&endpoint->senders);
        ok = true;
    }
    irq_restore(flags);
    return ok;
}

bool endpoint_receive_reserve(endpoint_t *endpoint, endpoint_message_t *out)
{
    if (endpoint == 0 || out == 0) return false;
    irq_flags_t flags = irq_save();
    bool ok = false;
    if (!endpoint->closed && !endpoint->receive_reserved && endpoint->count != 0u) {
        endpoint->receive_reserved = true;
        *out = endpoint->queue[endpoint->head];
        ok = true;
    }
    irq_restore(flags);
    return ok;
}

bool endpoint_receive_commit(endpoint_t *endpoint, endpoint_message_t *out)
{
    if (endpoint == 0 || out == 0) return false;
    irq_flags_t flags = irq_save();
    bool ok = false;
    if (!endpoint->closed && endpoint->receive_reserved && endpoint->count != 0u) {
        *out = endpoint->queue[endpoint->head];
        endpoint->queue[endpoint->head].capability = 0;
        endpoint->head = (endpoint->head + 1u) % RADISH_IPC_QUEUE_DEPTH;
        --endpoint->count;
        endpoint->receive_reserved = false;
        (void)wait_queue_wake_one_locked(&endpoint->senders);
        (void)wait_queue_wake_one_locked(&endpoint->receivers);
        ok = true;
    }
    irq_restore(flags);
    return ok;
}

void endpoint_receive_abort(endpoint_t *endpoint)
{
    if (endpoint == 0) return;
    irq_flags_t flags = irq_save();
    if (endpoint->receive_reserved) {
        endpoint->receive_reserved = false;
        if (endpoint->closed) {
            for (uint32_t i = 0; i < RADISH_IPC_QUEUE_DEPTH; ++i) {
                endpoint_message_t *message =
                    &endpoint->queue[(endpoint->head + i) % RADISH_IPC_QUEUE_DEPTH];
                if (message->capability != 0) {
                    cap_node_unref(message->capability);
                    message->capability = 0;
                }
            }
            endpoint->count = 0;
        }
        (void)wait_queue_wake_one_locked(&endpoint->receivers);
    }
    irq_restore(flags);
}

bool endpoint_receive_revert(endpoint_t *endpoint, uint32_t head,
                             const endpoint_message_t *message)
{
    if (endpoint == 0 || message == 0 || head >= RADISH_IPC_QUEUE_DEPTH) return false;
    irq_flags_t flags = irq_save();
    bool ok = false;
    /* Caller contract: immediately after a successful queue commit whose
     * accompanying slot commit failed, with IRQs disabled. The queue is
     * not full after a commit (count was decremented) and no sender can
     * have overwritten the head slot in the same critical section. */
    if (!endpoint->closed && endpoint->count < RADISH_IPC_QUEUE_DEPTH) {
        endpoint->queue[head] = *message;
        endpoint->head = head;
        endpoint->count++;
        (void)wait_queue_wake_one_locked(&endpoint->senders);
        (void)wait_queue_wake_one_locked(&endpoint->receivers);
        ok = true;
    }
    irq_restore(flags);
    return ok;
}

uint32_t endpoint_count(const endpoint_t *endpoint)
{
    return endpoint != 0 ? endpoint->count : 0u;
}

bool endpoint_is_closed(const endpoint_t *endpoint)
{
    return endpoint != 0 && endpoint->closed;
}

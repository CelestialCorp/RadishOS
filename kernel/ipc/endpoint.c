#include "endpoint.h"
#include "mm/heap.h"

static void endpoint_release(kernel_object_t *object)
{
    endpoint_t *endpoint = (endpoint_t *)object;
    endpoint->closed = true;
    /* Drop any capabilities still riding queued messages. */
    for (uint32_t i = 0; i < RADISH_IPC_QUEUE_DEPTH; ++i) {
        if (endpoint->queue[(endpoint->head + i) % RADISH_IPC_QUEUE_DEPTH].capability != 0) {
            cap_node_unref(
                endpoint->queue[(endpoint->head + i) % RADISH_IPC_QUEUE_DEPTH].capability);
            endpoint->queue[(endpoint->head + i) % RADISH_IPC_QUEUE_DEPTH].capability = 0;
        }
    }
    endpoint->count = 0;
    (void)wait_queue_wake_all(&endpoint->senders);
    (void)wait_queue_wake_all(&endpoint->receivers);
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

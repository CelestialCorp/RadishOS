#include <radish.h>
#include <shared/protocol.h>

/* M5c cross-process IPC: the receiver blocks on the request channel
 * (0x101) until "ping" arrives, validates it and answers "pong" on
 * the reply channel (0x102) with the echoed request id. */

#define FAIL_BIT(n) (1u << (n))

int main(void)
{
    unsigned failures = 0;
    radish_handle_t requests = RADISH_BOOT_HANDLE_FIRST;        /* 0x101 */
    radish_handle_t replies = RADISH_BOOT_HANDLE(2u);           /* 0x102 */
    (void)radish_log(RADISH_LOG_INFO, "ipc_receiver: enter", 19);

    uint8_t buffer[RADISH_IPC_HEADER_SIZE + RADISH_IPC_PAYLOAD_MAX];
    long result = radish_ipc_recv(requests, buffer, sizeof(buffer), 0, 0);
    if (result != (long)(RADISH_IPC_HEADER_SIZE + 4u)) {
        failures |= FAIL_BIT(0);
        (void)radish_log(RADISH_LOG_ERROR, "ipc_receiver: recv failed", 25);
        return (int)failures;
    }

    radish_ipc_header_t *ping = (radish_ipc_header_t *)(void *)buffer;
    if (ping->version != RADISH_IPC_VERSION || ping->type != 1u ||
        ping->request_id != 0x50494e47ull || ping->length != 4u)
        failures |= FAIL_BIT(1);
    if (buffer[RADISH_IPC_HEADER_SIZE + 0u] != 'p' ||
        buffer[RADISH_IPC_HEADER_SIZE + 1u] != 'i' ||
        buffer[RADISH_IPC_HEADER_SIZE + 2u] != 'n' ||
        buffer[RADISH_IPC_HEADER_SIZE + 3u] != 'g')
        failures |= FAIL_BIT(2);

    radish_ipc_header_t pong;
    pong.version = RADISH_IPC_VERSION;
    pong.type = 2u;
    pong.length = 4u;
    pong.request_id = ping->request_id;
    pong.cap_handle = RADISH_HANDLE_INVALID;
    pong.flags = 0;
    uint8_t message[RADISH_IPC_HEADER_SIZE + 4u];
    for (uint32_t i = 0; i < RADISH_IPC_HEADER_SIZE; ++i)
        message[i] = ((const uint8_t *)(const void *)&pong)[i];
    message[RADISH_IPC_HEADER_SIZE + 0u] = 'p';
    message[RADISH_IPC_HEADER_SIZE + 1u] = 'o';
    message[RADISH_IPC_HEADER_SIZE + 2u] = 'n';
    message[RADISH_IPC_HEADER_SIZE + 3u] = 'g';
    result = radish_ipc_send(replies, message, sizeof(message), 0,
                             RADISH_HANDLE_INVALID, 0);
    if (result != (long)sizeof(message)) failures |= FAIL_BIT(3);

    if (radish_handle_close(requests) != RADISH_OK) failures |= FAIL_BIT(4);
    if (radish_handle_close(replies) != RADISH_OK) failures |= FAIL_BIT(5);
    if (failures == 0)
        (void)radish_log(RADISH_LOG_INFO, "ipc_receiver: served ping", 25);
    return (int)failures;
}

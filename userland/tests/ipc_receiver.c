#include <radish.h>
#include <shared/protocol.h>

/* M5c cross-process IPC: the receiver blocks on the request channel
 * (0x101) until "ping" arrives, validates it and answers "pong" on
 * the reply channel (0x102) with the echoed request id. */

#define FAIL_BIT(n) (1u << (n))

static const uint8_t read_only_output[RADISH_IPC_HEADER_SIZE +
                                      sizeof(radish_u64)];

int main(void)
{
    unsigned failures = 0;
    radish_handle_t requests = RADISH_BOOT_HANDLE_FIRST;        /* 0x101 */
    radish_handle_t replies = RADISH_BOOT_HANDLE(2u);           /* 0x102 */
    (void)radish_log(RADISH_LOG_INFO, "ipc_receiver: enter", 19);

    uint8_t buffer[RADISH_IPC_HEADER_SIZE + RADISH_IPC_PAYLOAD_MAX];
    radish_u64 sender_pid = 0;
    long result = radish_ipc_recv_from(
        requests, buffer, sizeof(buffer), 0,
        (radish_u64 *)(uintptr_t)UINT64_C(0x0000800000000000));
    if (result != RADISH_ERR_FAULT) failures |= FAIL_BIT(0);
    result = radish_ipc_recv(requests, (void *)(uintptr_t)UINT64_C(0x0000800000000000),
                             sizeof(buffer), RADISH_IPC_NONBLOCK);
    if (result != RADISH_ERR_FAULT) failures |= FAIL_BIT(1);
    result = radish_ipc_recv(requests, buffer,
                             RADISH_IPC_HEADER_SIZE + sizeof(sender_pid) - 1u,
                             RADISH_IPC_NONBLOCK);
    if (result != RADISH_ERR_TOO_BIG) failures |= FAIL_BIT(2);
    result = radish_ipc_recv(requests, (void *)(uintptr_t)read_only_output,
                             sizeof(read_only_output), RADISH_IPC_NONBLOCK);
    if (result != RADISH_ERR_FAULT) failures |= FAIL_BIT(3);
    result = radish_ipc_recv_from(requests, buffer, sizeof(buffer),
                                  RADISH_IPC_NONBLOCK, (radish_u64 *)buffer);
    if (result != RADISH_ERR_INVALID) failures |= FAIL_BIT(9);

    radish_u64 receiver_pid = (radish_u64)radish_process_id();
    sender_pid = UINT64_MAX;
    result = radish_ipc_recv_from(requests, buffer, sizeof(buffer), 0,
                                  &sender_pid);
    if (result != RADISH_ERR_FAULT || sender_pid != UINT64_MAX)
        failures |= FAIL_BIT(8);

    radish_u64 first_sender_pid = 0;
    for (unsigned message_index = 0; message_index < 2u; ++message_index) {
        result = radish_ipc_recv_from(requests, buffer, sizeof(buffer), 0,
                                      &sender_pid);
        if (result != (long)(RADISH_IPC_HEADER_SIZE + sizeof(sender_pid))) {
            failures |= FAIL_BIT(4);
            return (int)failures;
        }

        radish_ipc_header_t *ping = (radish_ipc_header_t *)(void *)buffer;
        radish_u64 payload_pid = 0;
        for (uint32_t i = 0; i < sizeof(payload_pid); ++i)
            ((uint8_t *)(void *)&payload_pid)[i] =
                buffer[RADISH_IPC_HEADER_SIZE + i];
        if (ping->version != RADISH_IPC_VERSION || ping->type != 1u ||
            ping->request_id != 0x50494e47ull ||
            ping->length != sizeof(payload_pid) || sender_pid != payload_pid ||
            sender_pid == receiver_pid)
            failures |= FAIL_BIT(5);
        if (message_index == 0u) {
            first_sender_pid = sender_pid;
        } else if (sender_pid == first_sender_pid) {
            failures |= FAIL_BIT(6);
        }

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
        if (result != (long)sizeof(message)) failures |= FAIL_BIT(7);
    }

    if (radish_handle_close(requests) != RADISH_OK) failures |= FAIL_BIT(10);
    if (radish_handle_close(replies) != RADISH_OK) failures |= FAIL_BIT(11);
    if (failures == 0)
        (void)radish_log(RADISH_LOG_INFO, "ipc_receiver: served ping", 25);
    return (int)failures;
}

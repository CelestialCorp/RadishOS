#include <radish.h>
#include <shared/protocol.h>

/* M5c cross-process IPC: the sender delivers "ping" on the request
 * channel (bootstrap handle 0x101), then blocks on the reply channel
 * (0x102) until the peer's "pong" arrives. Exit code0 = full round
 * trip verified. Two channels keep messages unambiguous. */

#define FAIL_BIT(n) (1u << (n))

int main(void)
{
    unsigned failures = 0;
    radish_handle_t requests = RADISH_BOOT_HANDLE_FIRST;        /* 0x101 */
    radish_handle_t replies = RADISH_BOOT_HANDLE(2u);           /* 0x102 */
    (void)radish_log(RADISH_LOG_INFO, "ipc_sender: enter", 17);

    radish_ipc_header_t ping;
    ping.version = RADISH_IPC_VERSION;
    ping.type = 1u;
    ping.length = sizeof(radish_u64);
    ping.request_id = 0x50494e47ull; /* "PING" */
    ping.cap_handle = RADISH_HANDLE_INVALID;
    ping.flags = 0;
    /* Header and payload must be contiguous in the send buffer. */
    uint8_t ping_message[RADISH_IPC_HEADER_SIZE + sizeof(radish_u64)];
    radish_u64 sender_pid = (radish_u64)radish_process_id();
    for (uint32_t i = 0; i < RADISH_IPC_HEADER_SIZE; ++i)
        ping_message[i] = ((const uint8_t *)(const void *)&ping)[i];
    for (uint32_t i = 0; i < sizeof(sender_pid); ++i)
        ping_message[RADISH_IPC_HEADER_SIZE + i] =
            ((const uint8_t *)(const void *)&sender_pid)[i];
    long result = radish_ipc_send(requests, ping_message, sizeof(ping_message), 0,
                                  RADISH_HANDLE_INVALID, 0);
    if (result != (long)(RADISH_IPC_HEADER_SIZE + sizeof(radish_u64))) {
        failures |= FAIL_BIT(0);
        /* Do not block waiting for a reply that can never come. */
        (void)radish_log(RADISH_LOG_ERROR, "ipc_sender: send failed", 23);
        return (int)failures;
    }

    /* Blocking receive on the reply channel. */
    uint8_t buffer[RADISH_IPC_HEADER_SIZE + RADISH_IPC_PAYLOAD_MAX];
    result = radish_ipc_recv(replies, buffer, sizeof(buffer), 0);
    if (result != (long)(RADISH_IPC_HEADER_SIZE + 4u)) {
        failures |= FAIL_BIT(1);
        /* Encode the raw result as a decimal digit for diagnosis. */
        char diagnostic[28];
        const char *prefix = "ipc_sender: recv res=";
        for (unsigned i = 0; prefix[i] != '\0'; ++i) diagnostic[i] = prefix[i];
        unsigned pos = 21;
        long value = result;
        if (value < 0) {
            diagnostic[pos++] = '-';
            value = -value;
        }
        char digits[12];
        unsigned count = 0;
        do {
            digits[count++] = (char)('0' + (value % 10));
            value /= 10;
        } while (value != 0 && count < sizeof(digits));
        while (count > 0) diagnostic[pos++] = digits[--count];
        diagnostic[pos] = '\0';
        (void)radish_log(RADISH_LOG_ERROR, diagnostic, pos);
        return (int)failures;
    }
    radish_ipc_header_t *reply = (radish_ipc_header_t *)(void *)buffer;
    if (reply->version != RADISH_IPC_VERSION || reply->type != 2u ||
        reply->request_id != 0x50494e47ull || reply->length != 4u)
        failures |= FAIL_BIT(2);
    if (buffer[RADISH_IPC_HEADER_SIZE + 0u] != 'p' ||
        buffer[RADISH_IPC_HEADER_SIZE + 1u] != 'o' ||
        buffer[RADISH_IPC_HEADER_SIZE + 2u] != 'n' ||
        buffer[RADISH_IPC_HEADER_SIZE + 3u] != 'g')
        failures |= FAIL_BIT(3);

    if (radish_handle_close(requests) != RADISH_OK) failures |= FAIL_BIT(4);
    if (radish_handle_close(replies) != RADISH_OK) failures |= FAIL_BIT(5);
    if (failures == 0)
        (void)radish_log(RADISH_LOG_INFO, "ipc_sender: round trip ok", 25);
    return (int)failures;
}

#include <radish.h>
#include <shared/protocol.h>

/* M5d capability receiver: accepts a transferred SEND-only capability
 * from the request channel, proves it works (send on the secret
 * endpoint), acks the owner on the reply channel, then polls until
 * the owner's revocation invalidates this descendant handle. Exit
 * code0 = transfer + rights + revocation observed. */

#define FAIL_BIT(n) (1u << (n))
#define POLL_MAX 300000


static void log_failures(unsigned failures)
{
    char text[24];
    const char *prefix = "cap_receiver fail bit=";
    for (unsigned i = 0; prefix[i] != '\0'; ++i) text[i] = prefix[i];
    unsigned pos = 19;
    unsigned bit = 0;
    while (bit < 32u && (failures & (1u << bit)) == 0u) ++bit;
    text[pos++] = (char)('0' + (bit > 9u ? 9u : bit));
    text[pos++] = '\0';
    (void)radish_log(RADISH_LOG_ERROR, text, pos);
}

int main(void)
{
    unsigned failures = 0;
    radish_handle_t requests = RADISH_BOOT_HANDLE_FIRST;   /* 0x101 */
    radish_handle_t replies = RADISH_BOOT_HANDLE(2u);      /* 0x102 */
    (void)radish_log(RADISH_LOG_INFO, "cap_receiver: enter", 19);

    /* Bounded poll for the transfer message. */
    uint8_t buffer[RADISH_IPC_HEADER_SIZE + RADISH_IPC_PAYLOAD_MAX];
    radish_u64 sender_pid = 0;
    long result = RADISH_ERR_AGAIN;
    for (int attempt = 0; attempt < POLL_MAX; ++attempt) {
        result = radish_ipc_recv_from(
            requests, buffer, sizeof(buffer), RADISH_IPC_NONBLOCK,
            (radish_u64 *)(uintptr_t)UINT64_C(0x0000800000000000));
        if (result != RADISH_ERR_AGAIN) break;
        (void)radish_yield();
    }
    if (result != RADISH_ERR_FAULT) failures |= FAIL_BIT(9);

    result = RADISH_ERR_AGAIN;
    for (int attempt = 0; attempt < POLL_MAX; ++attempt) {
        result = radish_ipc_recv_from(requests, buffer, sizeof(buffer),
                                      RADISH_IPC_NONBLOCK, &sender_pid);
        if (result != RADISH_ERR_AGAIN) break;
        (void)radish_yield();
    }
    if (result != RADISH_ERR_FAULT) failures |= FAIL_BIT(10);
    else {
        radish_ipc_header_t *partial = (radish_ipc_header_t *)(void *)buffer;
        if (partial->cap_handle == RADISH_HANDLE_INVALID)
            failures |= FAIL_BIT(11);
        else {
            radish_cap_info_t stale_info;
            if (radish_cap_query(partial->cap_handle, &stale_info) !=
                RADISH_ERR_BAD_HANDLE)
                failures |= FAIL_BIT(12);
        }
    }

    result = RADISH_ERR_AGAIN;
    for (int attempt = 0; attempt < POLL_MAX; ++attempt) {
        result = radish_ipc_recv_from(requests, buffer, sizeof(buffer),
                                      RADISH_IPC_NONBLOCK, &sender_pid);
        if (result != RADISH_ERR_AGAIN) break;
        (void)radish_yield();
    }
    radish_handle_t transferred = RADISH_HANDLE_INVALID;
    if (result != (long)RADISH_IPC_HEADER_SIZE) failures |= FAIL_BIT(0);
    else {
        radish_ipc_header_t *message = (radish_ipc_header_t *)(void *)buffer;
        if (message->type != 9u || message->request_id != sender_pid ||
            sender_pid == (radish_u64)radish_process_id())
            failures |= FAIL_BIT(1);
        transferred = message->cap_handle;
        if (transferred == RADISH_HANDLE_INVALID) failures |= FAIL_BIT(2);
    }

    /* The transferred capability is SEND-only on an endpoint. */
    radish_cap_info_t info;
    if (transferred != RADISH_HANDLE_INVALID) {
        result = radish_cap_query(transferred, &info);
        if (result != RADISH_OK || info.type != RADISH_OBJECT_ENDPOINT ||
            info.rights != RADISH_RIGHT_SEND)
            failures |= FAIL_BIT(3);
        /* Receiving with it must be denied (missing RECV right). */
        uint8_t probe[RADISH_IPC_HEADER_SIZE + RADISH_IPC_PAYLOAD_MAX];
        result = radish_ipc_recv(transferred, probe, sizeof(probe), 0,
                                 RADISH_IPC_NONBLOCK);
        if (result != RADISH_ERR_DENIED) failures |= FAIL_BIT(4);
        /* Sending with it must work. */
        radish_ipc_header_t use;
        use.version = RADISH_IPC_VERSION;
        use.type = 11u;
        use.length = 0u;
        use.request_id = 0x55534531ull;
        use.cap_handle = RADISH_HANDLE_INVALID;
        use.flags = 0;
        result = radish_ipc_send(transferred, &use, RADISH_IPC_HEADER_SIZE,
                                 RADISH_IPC_NONBLOCK, RADISH_HANDLE_INVALID, 0);
        if (result != (long)RADISH_IPC_HEADER_SIZE) failures |= FAIL_BIT(5);
    }

    /* Ack the owner so it may revoke. */
    radish_ipc_header_t ack;
    ack.version = RADISH_IPC_VERSION;
    ack.type = 10u;
    ack.length = 1u;
    ack.request_id = sender_pid;
    ack.cap_handle = RADISH_HANDLE_INVALID;
    ack.flags = 0;
    uint8_t message[RADISH_IPC_HEADER_SIZE + 1u];
    for (uint32_t i = 0; i < RADISH_IPC_HEADER_SIZE; ++i)
        message[i] = ((const uint8_t *)(const void *)&ack)[i];
    message[RADISH_IPC_HEADER_SIZE] = 'K';
    result = radish_ipc_send(replies, message, sizeof(message), 0,
                             RADISH_HANDLE_INVALID, 0);
    if (result != (long)sizeof(message)) failures |= FAIL_BIT(6);

    /* Poll until the owner's revocation reaches this descendant. */
    bool revoked_seen = false;
    for (int attempt = 0; attempt < POLL_MAX; ++attempt) {
        result = radish_cap_query(transferred, &info);
        if (result == RADISH_ERR_BAD_HANDLE ||
            (result == RADISH_OK && info.state == RADISH_CAP_STATE_REVOKED)) {
            revoked_seen = true;
            break;
        }
        (void)radish_yield();
    }
    if (!revoked_seen) failures |= FAIL_BIT(7);
    /* Using a revoked handle must also fail. */
    if (revoked_seen) {
        radish_ipc_header_t use;
        use.version = RADISH_IPC_VERSION;
        use.type = 12u;
        use.length = 0u;
        use.request_id = 0;
        use.cap_handle = RADISH_HANDLE_INVALID;
        use.flags = 0;
        result = radish_ipc_send(transferred, &use, RADISH_IPC_HEADER_SIZE,
                                 RADISH_IPC_NONBLOCK, RADISH_HANDLE_INVALID, 0);
        if (result != RADISH_ERR_BAD_HANDLE) failures |= FAIL_BIT(8);
    }

    (void)radish_handle_close(requests);
    (void)radish_handle_close(replies);
    if (failures == 0)
        (void)radish_log(RADISH_LOG_INFO, "cap_receiver: revocation seen", 29);
    else
        log_failures(failures);
    return (int)failures;
}

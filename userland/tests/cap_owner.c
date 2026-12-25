#include <radish.h>
#include <shared/protocol.h>

/* M5d capability owner: derives a SEND-only capability from its
 * bootstrap root (third grant = 0x103), transfers it to the peer on
 * the request channel, waits for the peer's ack on the reply channel
 * (bounded poll), then revokes the root — which must invalidate the
 * peer's descendant. Blocking waits are bounded polls so a dead peer
 * cannot turn this test into a timeout. */

#define FAIL_BIT(n) (1u << (n))
#define POLL_MAX 300000

static long poll_recv(radish_handle_t channel, void *buffer, unsigned long size)
{
    for (int attempt = 0; attempt < POLL_MAX; ++attempt) {
        long result = radish_ipc_recv(channel, buffer, size, RADISH_IPC_NONBLOCK, 0);
        if (result != RADISH_ERR_AGAIN) return result;
        (void)radish_yield();
    }
    return RADISH_ERR_STATE; /* poll exhausted */
}


static void log_failures(unsigned failures)
{
    char text[24];
    const char *prefix = "cap_owner fail bit=";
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
    radish_handle_t secret = RADISH_BOOT_HANDLE(3u);       /* 0x103 */
    (void)radish_log(RADISH_LOG_INFO, "cap_owner: enter", 16);

    radish_cap_info_t info;
    long result = radish_cap_query(secret, &info);
    if (result != RADISH_OK || info.type != RADISH_OBJECT_ENDPOINT ||
        info.rights != (RADISH_RIGHT_SEND | RADISH_RIGHT_RECV | RADISH_RIGHT_DELEGATE))
        failures |= FAIL_BIT(0);

    /* Equal-right derivation is not a reduction and must be denied. */
    radish_handle_t unchanged = RADISH_HANDLE_INVALID;
    result = radish_cap_derive(secret,
                               RADISH_RIGHT_SEND | RADISH_RIGHT_RECV |
                                   RADISH_RIGHT_DELEGATE,
                               &unchanged);
    if (result != RADISH_ERR_DENIED) failures |= FAIL_BIT(8);

    /* The transferred cap must itself be delegatable (DELEGATE) but
     * is sent with SEND only, so the peer receives SEND-only. */
    radish_handle_t send_only = RADISH_HANDLE_INVALID;
    result = radish_cap_derive(secret, RADISH_RIGHT_SEND | RADISH_RIGHT_DELEGATE,
                               &send_only);
    if (result != RADISH_OK || send_only == RADISH_HANDLE_INVALID)
        failures |= FAIL_BIT(1);

    /* Transfer the derived capability with the message. */
    radish_ipc_header_t transfer;
    transfer.version = RADISH_IPC_VERSION;
    transfer.type = 9u;
    transfer.length = 0u;
    transfer.request_id = (radish_u64)radish_process_id();
    transfer.cap_handle = RADISH_HANDLE_INVALID;
    transfer.flags = 0;
    /* IPC transfer must also strictly reduce the source rights. */
    result = radish_ipc_send(requests, &transfer, RADISH_IPC_HEADER_SIZE, 0,
                             send_only, RADISH_RIGHT_SEND | RADISH_RIGHT_DELEGATE);
    if (result != RADISH_ERR_DENIED) failures |= FAIL_BIT(9);
    result = radish_ipc_send(requests, &transfer, RADISH_IPC_HEADER_SIZE, 0,
                             send_only, RADISH_RIGHT_SEND);
    if (result != (long)RADISH_IPC_HEADER_SIZE) failures |= FAIL_BIT(2);

    /* Wait for the peer's ack before revoking (bounded). */
    uint8_t buffer[RADISH_IPC_HEADER_SIZE + RADISH_IPC_PAYLOAD_MAX];
    result = poll_recv(replies, buffer, sizeof(buffer));
    if (result != (long)(RADISH_IPC_HEADER_SIZE + 1u)) failures |= FAIL_BIT(3);
    else {
        radish_ipc_header_t *ack = (radish_ipc_header_t *)(void *)buffer;
        if (ack->type != 10u ||
            ack->request_id != (radish_u64)radish_process_id() ||
            buffer[RADISH_IPC_HEADER_SIZE] != 'K')
            failures |= FAIL_BIT(4);
    }

    /* Revoke the root: own slot becomes stale immediately. */
    result = radish_cap_revoke(secret);
    if (result != RADISH_OK) failures |= FAIL_BIT(5);
    result = radish_cap_query(secret, &info);
    if (result != RADISH_ERR_BAD_HANDLE) failures |= FAIL_BIT(6);
    /* The derived handle keeps an open slot but its node is revoked. */
    result = radish_cap_query(send_only, &info);
    if (!(result == RADISH_ERR_BAD_HANDLE ||
          (result == RADISH_OK && info.state == RADISH_CAP_STATE_REVOKED)))
        failures |= FAIL_BIT(7);

    (void)radish_handle_close(requests);
    (void)radish_handle_close(replies);
    if (failures == 0)
        (void)radish_log(RADISH_LOG_INFO, "cap_owner: revoked subtree", 26);
    else
        log_failures(failures);
    return (int)failures;
}

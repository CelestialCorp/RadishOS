#include <radish.h>
#include <shared/protocol.h>

/* M6 Blocco 1: ring-3 receiver for the two-sender IPC identity test.
 *
 * Contract exercised (see docs/spec/ipc-model.md):
 *   1. A sender's message must stay queued when a receive fails because
 *      the caller-supplied PID pointer is invalid.
 *   2. Retrying with a valid pointer must deliver the same message once
 *      and return the kernel-authenticated sender PID (equal to the PID
 *      echoed in the payload, different from the receiver).
 *   3. Two distinct senders on one endpoint must expose distinct PIDs.
 *   4. The four-argument radish_ipc_recv must work without a PID output.
 *   5. Injected/invalid copy paths (too-small buffer, invalid output
 *      pointer, overlapping PID/output buffers) must not consume the
 *      message; a retry must succeed and the queue must not gain
 *      duplicates.
 *
 * The kernel test arms the injected copy-failure hook before starting
 * the pair; the retry loop below therefore also exercises the
 * "copy failed after the output copy, message still queued" path.
 */

#define FAIL_BIT(n) (1u << (n))
#define POLL_MAX 300000
#define RETRY_MAX 32u

static void log_failures(unsigned failures)
{
    char text[24];
    const char *prefix = "ipc_receiver fail bit=";
    for (unsigned i = 0; prefix[i] != '\0'; ++i) text[i] = prefix[i];
    unsigned pos = 19;
    unsigned bit = 0;
    while (bit < 32u && (failures & (1u << bit)) == 0u) ++bit;
    text[pos++] = (char)('0' + (bit > 9u ? 9u : bit));
    text[pos++] = '\0';
    (void)radish_log(RADISH_LOG_ERROR, text, pos);
}

/* Retry only on FAULT: the contract is that a failed receive leaves the
 * message queued, so a retry with valid pointers must succeed. AGAIN is
 * returned as-is so a lost message is reported as a failure, not hidden
 * by a retry. */
static long recv_retry_from(radish_handle_t channel, void *buffer,
                            unsigned long size, radish_u64 *pid_out,
                            unsigned max_attempts)
{
    long last = RADISH_ERR_AGAIN;
    for (unsigned attempt = 0; attempt < max_attempts; ++attempt) {
        last = radish_ipc_recv_from(channel, buffer, size, 0, pid_out);
        if (last != RADISH_ERR_FAULT) return last;
        (void)radish_yield();
    }
    return last;
}

static long poll_recv(radish_handle_t channel, void *buffer, unsigned long size)
{
    for (unsigned attempt = 0; attempt < POLL_MAX; ++attempt) {
        long result = radish_ipc_recv(channel, buffer, size, RADISH_IPC_NONBLOCK);
        if (result != RADISH_ERR_AGAIN) return result;
        (void)radish_yield();
    }
    return RADISH_ERR_AGAIN;
}

static int parse_ping(const uint8_t *buffer, radish_u64 *out_pid)
{
    const radish_ipc_header_t *header = (const radish_ipc_header_t *)(const void *)buffer;
    if (header->version != RADISH_IPC_VERSION || header->type != 1u)
        return -1;
    if (header->length != sizeof(radish_u64) || header->request_id != 0x50494e47ull)
        return -1;
    if (header->cap_handle != RADISH_HANDLE_INVALID)
        return -1;
    radish_u64 pid = 0;
    for (uint32_t i = 0; i < sizeof(pid); ++i)
        ((uint8_t *)&pid)[i] = buffer[RADISH_IPC_HEADER_SIZE + i];
    *out_pid = pid;
    return 0;
}

static long send_pong(radish_handle_t replies, uint64_t request_id)
{
    radish_ipc_header_t pong;
    pong.version = RADISH_IPC_VERSION;
    pong.type = 2u;
    pong.length = 4u;
    pong.request_id = request_id;
    pong.cap_handle = RADISH_HANDLE_INVALID;
    pong.flags = 0;
    uint8_t message[RADISH_IPC_HEADER_SIZE + 4u];
    for (uint32_t i = 0; i < RADISH_IPC_HEADER_SIZE; ++i)
        message[i] = ((const uint8_t *)(const void *)&pong)[i];
    message[RADISH_IPC_HEADER_SIZE + 0u] = 'p';
    message[RADISH_IPC_HEADER_SIZE + 1u] = 'o';
    message[RADISH_IPC_HEADER_SIZE + 2u] = 'n';
    message[RADISH_IPC_HEADER_SIZE + 3u] = 'g';
    return radish_ipc_send(replies, message, sizeof(message), 0,
                          RADISH_HANDLE_INVALID, 0);
}

static long send_probe(radish_handle_t requests)
{
    radish_ipc_header_t probe;
    probe.version = RADISH_IPC_VERSION;
    probe.type = 20u;
    probe.length = 4u;
    probe.request_id = 0x50524f42ull; /* "PROB" */
    probe.cap_handle = RADISH_HANDLE_INVALID;
    probe.flags = 0;
    uint8_t message[RADISH_IPC_HEADER_SIZE + 4u];
    for (uint32_t i = 0; i < RADISH_IPC_HEADER_SIZE; ++i)
        message[i] = ((const uint8_t *)(const void *)&probe)[i];
    message[RADISH_IPC_HEADER_SIZE + 0u] = 'p';
    message[RADISH_IPC_HEADER_SIZE + 1u] = 'r';
    message[RADISH_IPC_HEADER_SIZE + 2u] = 'o';
    message[RADISH_IPC_HEADER_SIZE + 3u] = 'b';
    return radish_ipc_send(requests, message, sizeof(message), 0,
                          RADISH_HANDLE_INVALID, 0);
}

static int parse_probe(const uint8_t *buffer)
{
    const radish_ipc_header_t *header = (const radish_ipc_header_t *)(const void *)buffer;
    if (header->version != RADISH_IPC_VERSION || header->type != 20u)
        return -1;
    if (header->length != 4u || header->request_id != 0x50524f42ull)
        return -1;
    if (header->cap_handle != RADISH_HANDLE_INVALID)
        return -1;
    if (buffer[RADISH_IPC_HEADER_SIZE + 0u] != 'p' ||
        buffer[RADISH_IPC_HEADER_SIZE + 1u] != 'r' ||
        buffer[RADISH_IPC_HEADER_SIZE + 2u] != 'o' ||
        buffer[RADISH_IPC_HEADER_SIZE + 3u] != 'b')
        return -1;
    return 0;
}

int main(void)
{
    unsigned failures = 0;
    radish_handle_t requests = RADISH_BOOT_HANDLE_FIRST; /* 0x101 */
    radish_handle_t replies = RADISH_BOOT_HANDLE(2u);     /* 0x102 */
    (void)radish_log(RADISH_LOG_INFO, "ipc_receiver: enter", 19);

    uint8_t buffer[RADISH_IPC_HEADER_SIZE + RADISH_IPC_PAYLOAD_MAX];
    radish_u64 receiver_pid = (radish_u64)radish_process_id();
    radish_u64 sender_pid = 0;
    radish_u64 first_pid = 0;
    radish_u64 second_pid = 0;

    /* --- Phase 0: invalid PID pointer must not consume the message. ---
     * Poll with NONBLOCK: while the queue is empty this returns AGAIN;
     * once a sender message is queued the invalid PID pointer is
     * rejected with FAULT before any reservation/copy. */
    for (unsigned attempt = 0; attempt < POLL_MAX; ++attempt) {
        long result = radish_ipc_recv_from(
            requests, buffer, sizeof(buffer), RADISH_IPC_NONBLOCK,
            (radish_u64 *)(uintptr_t)UINT64_C(0x0000800000000000));
        if (result == RADISH_ERR_FAULT) break;
        if (result != RADISH_ERR_AGAIN) {
            failures |= FAIL_BIT(0);
            break;
        }
        (void)radish_yield();
    }
    if (failures & FAIL_BIT(0)) goto done;

    /* --- Phase 1: retry with valid pointers; same message, real PID. --- */
    long result = recv_retry_from(requests, buffer, sizeof(buffer), &sender_pid,
                                 RETRY_MAX);
    if (result != (long)(RADISH_IPC_HEADER_SIZE + sizeof(radish_u64))) {
        failures |= FAIL_BIT(1);
        goto done;
    }
    radish_u64 payload_pid = 0;
    if (parse_ping(buffer, &payload_pid) != 0 || payload_pid != sender_pid ||
        sender_pid == receiver_pid) {
        failures |= FAIL_BIT(2);
        goto done;
    }
    first_pid = sender_pid;
    if (send_pong(replies, ((const radish_ipc_header_t *)(const void *)buffer)->request_id) !=
        (long)(RADISH_IPC_HEADER_SIZE + 4u)) {
        failures |= FAIL_BIT(3);
        goto done;
    }

    /* --- Phase 2: receive the second message without requesting PID. --- */
    result = poll_recv(requests, buffer, sizeof(buffer));
    if (result != (long)(RADISH_IPC_HEADER_SIZE + sizeof(radish_u64))) {
        failures |= FAIL_BIT(4);
        goto done;
    }
    if (parse_ping(buffer, &second_pid) != 0 || second_pid == receiver_pid ||
        second_pid == first_pid) {
        failures |= FAIL_BIT(5);
        goto done;
    }
    if (send_pong(replies, ((const radish_ipc_header_t *)(const void *)buffer)->request_id) !=
        (long)(RADISH_IPC_HEADER_SIZE + 4u)) {
        failures |= FAIL_BIT(6);
        goto done;
    }

    /* --- Phase 3: self-IPC probes prove rollback for plain messages. --- */
    if (send_probe(requests) != (long)(RADISH_IPC_HEADER_SIZE + 4u)) {
        failures |= FAIL_BIT(7);
        goto done;
    }

    /* Too-small buffer: TOO_BIG, message stays queued. */
    uint8_t small[RADISH_IPC_HEADER_SIZE + 3u];
    result = radish_ipc_recv(requests, small, sizeof(small), RADISH_IPC_NONBLOCK);
    if (result != RADISH_ERR_TOO_BIG) failures |= FAIL_BIT(8);

    /* Retry with a valid buffer: exactly one delivery, PID is the
     * receiver itself (the probe was sent by the receiver). */
    result = recv_retry_from(requests, buffer, sizeof(buffer), &sender_pid, RETRY_MAX);
    if (result != (long)(RADISH_IPC_HEADER_SIZE + 4u) ||
        parse_probe(buffer) != 0 || sender_pid != receiver_pid) {
        failures |= FAIL_BIT(9);
        goto done;
    }

    /* Invalid output pointer: FAULT, message stays queued. Send a fresh
     * probe so the negative path has a message to reject. */
    if (send_probe(requests) != (long)(RADISH_IPC_HEADER_SIZE + 4u)) {
        failures |= FAIL_BIT(7);
        goto done;
    }
    result = radish_ipc_recv_from(
        requests, (void *)(uintptr_t)UINT64_C(0x0000800000000000),
        sizeof(buffer), RADISH_IPC_NONBLOCK, &sender_pid);
    if (result != RADISH_ERR_FAULT) failures |= FAIL_BIT(10);

    result = recv_retry_from(requests, buffer, sizeof(buffer), &sender_pid, RETRY_MAX);
    if (result != (long)(RADISH_IPC_HEADER_SIZE + 4u) ||
        parse_probe(buffer) != 0 || sender_pid != receiver_pid) {
        failures |= FAIL_BIT(11);
        goto done;
    }

    /* Overlapping PID/output buffers: INVALID, message stays queued. Send
     * a fresh probe for the same reason. */
    if (send_probe(requests) != (long)(RADISH_IPC_HEADER_SIZE + 4u)) {
        failures |= FAIL_BIT(7);
        goto done;
    }
    result = radish_ipc_recv_from(requests, buffer, sizeof(buffer),
                                 RADISH_IPC_NONBLOCK,
                                 (radish_u64 *)(uintptr_t)buffer);
    if (result != RADISH_ERR_INVALID) failures |= FAIL_BIT(12);

    result = recv_retry_from(requests, buffer, sizeof(buffer), &sender_pid, RETRY_MAX);
    if (result != (long)(RADISH_IPC_HEADER_SIZE + 4u) ||
        parse_probe(buffer) != 0 || sender_pid != receiver_pid) {
        failures |= FAIL_BIT(13);
        goto done;
    }

    /* The queue must be empty now: no duplicate from any rollback. */
    result = radish_ipc_recv(requests, buffer, sizeof(buffer), RADISH_IPC_NONBLOCK);
    if (result != RADISH_ERR_AGAIN) failures |= FAIL_BIT(14);

    if (failures == 0)
        (void)radish_log(RADISH_LOG_INFO, "ipc_receiver: identity/rollback ok", 27);
    else
        log_failures(failures);

done:
    if (radish_handle_close(requests) != RADISH_OK) failures |= FAIL_BIT(20);
    if (radish_handle_close(replies) != RADISH_OK) failures |= FAIL_BIT(21);
    return (int)failures;
}
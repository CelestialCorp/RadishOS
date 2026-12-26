#include <radish.h>
#include <shared/protocol.h>

/* M6 Blocco 1: ring-3 capability receiver.
 *
 * Contract exercised:
 *   1. A receive with an invalid PID pointer must return FAULT and must
 *      not publish or consume the transferred capability.
 *   2. With the kernel's injected copy failure (armed by the kernel
 *      test), the first valid receive can fail after the output copy:
 *      the reserved handle must be unusable (BAD_HANDLE) and must not
 *      equal the handle delivered by the retry.
 *   3. The retry must deliver the same message exactly once, with the
 *      sender PID and a SEND-only endpoint capability that works
 *      (SEND allowed, RECV denied).
 *   4. Closing a derived capability must invalidate only that handle;
 *      the root endpoint handle must remain usable.
 *   5. After the owner revokes the root, the transferred descendant
 *      must be unusable for SEND (BAD_HANDLE) and the revocation must
 *      be observable.
 *
 * Exit code 0 = all checks passed. The kernel test arms
 * syscall_test_fail_ipc_copy_after(1) before starting the pair, so the
 * post-copy rollback path is exercised on every kernel-test run.
 */

#define FAIL_BIT(n) (1u << (n))
#define POLL_MAX 300000
#define RETRY_MAX 32u
#define SENTINEL 0xAAAAAAAAu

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

static long copy_bytes(uint8_t *dst, const uint8_t *src, unsigned long size)
{
    for (unsigned long i = 0; i < size; ++i) dst[i] = src[i];
    return 0;
}

/* One non-blocking receive attempt into a sentinel-filled buffer. On
 * FAULT, report the handle the kernel wrote (if any) so the caller can
 * prove it was rolled back. On success, copy the message to out_buffer. */
static long cap_receive_once(radish_handle_t channel, uint8_t *out_buffer,
                             unsigned long size, radish_u64 *pid_out,
                             radish_handle_t *attempted_handle)
{
    uint8_t buffer[RADISH_IPC_HEADER_SIZE + RADISH_IPC_PAYLOAD_MAX];
    for (unsigned i = 0; i < sizeof(buffer); ++i) buffer[i] = 0xAAu;

    long result = radish_ipc_recv_from(channel, buffer, size, 0, pid_out);
    if (result == RADISH_ERR_FAULT) {
        radish_handle_t h =
            ((radish_ipc_header_t *)(const void *)buffer)->cap_handle;
        *attempted_handle = (h == SENTINEL) ? RADISH_HANDLE_INVALID : h;
        return result;
    }
    if (result == RADISH_ERR_AGAIN) {
        *attempted_handle = RADISH_HANDLE_INVALID;
        return result;
    }
    copy_bytes(out_buffer, buffer, size);
    *attempted_handle = RADISH_HANDLE_INVALID;
    return result;
}

/* Retry on FAULT only. A failed receive leaves the message queued, so
 * the retry must deliver it. The last handle written by a failed attempt
 * is returned in *failed_handle (INVALID if the failure happened before
 * the output copy). */
static long cap_receive_retry(radish_handle_t channel, uint8_t *out_buffer,
                              unsigned long size, radish_u64 *pid_out,
                              radish_handle_t *failed_handle,
                              unsigned max_attempts)
{
    *failed_handle = RADISH_HANDLE_INVALID;
    long last = RADISH_ERR_AGAIN;
    for (unsigned attempt = 0; attempt < max_attempts; ++attempt) {
        radish_handle_t attempted = RADISH_HANDLE_INVALID;
        last = cap_receive_once(channel, out_buffer, size, pid_out, &attempted);
        if (last == RADISH_ERR_FAULT) {
            if (attempted != RADISH_HANDLE_INVALID)
                *failed_handle = attempted;
            (void)radish_yield();
            continue;
        }
        return last;
    }
    return last;
}

static int parse_transfer(const uint8_t *buffer, radish_u64 *out_request_id,
                          radish_handle_t *out_handle)
{
    const radish_ipc_header_t *header = (const radish_ipc_header_t *)(const void *)buffer;
    if (header->version != RADISH_IPC_VERSION || header->type != 9u)
        return -1;
    if (header->length != 0u)
        return -1;
    if (header->cap_handle == RADISH_HANDLE_INVALID)
        return -1;
    *out_request_id = header->request_id;
    *out_handle = (radish_handle_t)header->cap_handle;
    return 0;
}

static long send_ack(radish_handle_t replies, radish_u64 sender_pid)
{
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
    return radish_ipc_send(replies, message, sizeof(message), 0,
                          RADISH_HANDLE_INVALID, 0);
}

int main(void)
{
    unsigned failures = 0;
    radish_handle_t requests = RADISH_BOOT_HANDLE_FIRST; /* 0x101 */
    radish_handle_t replies = RADISH_BOOT_HANDLE(2u);     /* 0x102 */
    (void)radish_log(RADISH_LOG_INFO, "cap_receiver: enter", 19);

    uint8_t buffer[RADISH_IPC_HEADER_SIZE + RADISH_IPC_PAYLOAD_MAX];
    radish_u64 sender_pid = 0;
    radish_u64 request_id = 0;
    radish_u64 receiver_pid = (radish_u64)radish_process_id();
    radish_handle_t transferred = RADISH_HANDLE_INVALID;
    radish_handle_t failed_handle = RADISH_HANDLE_INVALID;
    radish_cap_info_t info;

    /* --- Phase 0: invalid PID pointer must not consume the message or
     * publish a handle. The buffer is zeroed so a pre-copy failure leaves
     * no plausible handle behind. --- */
    uint8_t fault_buffer[RADISH_IPC_HEADER_SIZE + RADISH_IPC_PAYLOAD_MAX] = {0};
    for (unsigned attempt = 0; attempt < POLL_MAX; ++attempt) {
        long result = radish_ipc_recv_from(
            requests, fault_buffer, sizeof(fault_buffer), RADISH_IPC_NONBLOCK,
            (radish_u64 *)(uintptr_t)UINT64_C(0x0000800000000000));
        if (result == RADISH_ERR_FAULT) break;
        if (result != RADISH_ERR_AGAIN) {
            failures |= FAIL_BIT(0);
            goto done;
        }
        (void)radish_yield();
    }
    if (failures & FAIL_BIT(0)) goto done;
    {
        radish_handle_t hinted =
            ((radish_ipc_header_t *)(const void *)fault_buffer)->cap_handle;
        if (hinted != RADISH_HANDLE_INVALID) {
            if (radish_cap_query(hinted, &info) != RADISH_ERR_BAD_HANDLE)
                failures |= FAIL_BIT(1);
        }
    }

    /* --- Phase 1: retry with valid pointers. Under the kernel test the
     * injected copy failure can fail after the output copy; capture that
     * handle and prove it is unusable and distinct from the committed one. --- */
    long result = cap_receive_retry(requests, buffer, sizeof(buffer), &sender_pid,
                                   &failed_handle, RETRY_MAX);
    if (result != (long)RADISH_IPC_HEADER_SIZE) {
        failures |= FAIL_BIT(2);
        goto done;
    }
    if (parse_transfer(buffer, &request_id, &transferred) != 0) {
        failures |= FAIL_BIT(3);
        goto done;
    }
    if (sender_pid != request_id) failures |= FAIL_BIT(19);
    if (sender_pid == receiver_pid) failures |= FAIL_BIT(4);
    if (failed_handle != RADISH_HANDLE_INVALID) {
        if (failed_handle == transferred) failures |= FAIL_BIT(5);
        if (radish_cap_query(failed_handle, &info) != RADISH_ERR_BAD_HANDLE)
            failures |= FAIL_BIT(6);
    }

    /* --- Phase 2: the committed capability must work: SEND-only,
     * RECV denied, and the message must not have been duplicated. --- */
    if (radish_cap_query(transferred, &info) != RADISH_OK ||
        info.type != RADISH_OBJECT_ENDPOINT ||
        info.rights != RADISH_RIGHT_SEND ||
        (info.state != RADISH_CAP_STATE_VALID &&
         info.state != RADISH_CAP_STATE_REVOKED))
        failures |= FAIL_BIT(7);
    {
        uint8_t probe[RADISH_IPC_HEADER_SIZE + RADISH_IPC_PAYLOAD_MAX];
        radish_ipc_header_t use;
        use.version = RADISH_IPC_VERSION;
        use.type = 11u;
        use.length = 0u;
        use.request_id = 0x55534531ull;
        use.cap_handle = RADISH_HANDLE_INVALID;
        use.flags = 0;
        if (radish_ipc_recv(transferred, probe, sizeof(probe), RADISH_IPC_NONBLOCK) !=
            RADISH_ERR_DENIED)
            failures |= FAIL_BIT(8);
        use.type = 12u;
        result = radish_ipc_send(transferred, &use, RADISH_IPC_HEADER_SIZE,
                                 RADISH_IPC_NONBLOCK, RADISH_HANDLE_INVALID, 0);
        if (result != (long)RADISH_IPC_HEADER_SIZE) failures |= FAIL_BIT(9);
    }
    /* No duplicate of the delivered message may remain queued. */
    result = radish_ipc_recv(requests, buffer, sizeof(buffer), RADISH_IPC_NONBLOCK);
    if (result != RADISH_ERR_AGAIN) failures |= FAIL_BIT(10);

    /* --- Phase 3: close coherence for a derived capability. Closing a
     * derived handle must invalidate only that handle; the root endpoint
     * handle must remain usable. --- */
    {
        radish_handle_t derived = RADISH_HANDLE_INVALID;
        if (radish_cap_derive(requests, RADISH_RIGHT_SEND, &derived) != RADISH_OK ||
            derived == RADISH_HANDLE_INVALID) {
            failures |= FAIL_BIT(11);
        } else {
            if (radish_cap_query(derived, &info) != RADISH_OK ||
                info.rights != RADISH_RIGHT_SEND)
                failures |= FAIL_BIT(12);
            if (radish_handle_close(derived) != RADISH_OK)
                failures |= FAIL_BIT(13);
            else if (radish_cap_query(derived, &info) != RADISH_ERR_BAD_HANDLE)
                failures |= FAIL_BIT(14);
            /* The root must still be resolvable and usable. */
            if (radish_cap_query(requests, &info) != RADISH_OK ||
                info.rights != (RADISH_RIGHT_SEND | RADISH_RIGHT_RECV |
                                RADISH_RIGHT_DELEGATE))
                failures |= FAIL_BIT(15);
        }
    }

    /* --- Phase 4: ack the owner, then observe revocation of the
     * transferred descendant. --- */
    result = send_ack(replies, sender_pid);
    if (result != (long)(RADISH_IPC_HEADER_SIZE + 1u)) failures |= FAIL_BIT(16);

    bool revoked_seen = false;
    for (unsigned attempt = 0; attempt < POLL_MAX; ++attempt) {
        result = radish_cap_query(transferred, &info);
        if (result == RADISH_ERR_BAD_HANDLE ||
            (result == RADISH_OK && info.state == RADISH_CAP_STATE_REVOKED)) {
            revoked_seen = true;
            break;
        }
        (void)radish_yield();
    }
    if (!revoked_seen) failures |= FAIL_BIT(17);

    /* After revocation the capability must not be usable for SEND. */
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
        if (result != RADISH_ERR_BAD_HANDLE) failures |= FAIL_BIT(18);
    }

    if (failures == 0)
        (void)radish_log(RADISH_LOG_INFO, "cap_receiver: rollback/commit ok", 28);
    else
        log_failures(failures);

done:
    (void)radish_handle_close(requests);
    (void)radish_handle_close(replies);
    return (int)failures;
}
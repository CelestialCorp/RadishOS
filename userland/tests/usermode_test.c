#include <radish.h>

/* M5 ring-3 acceptance program: exercises the whole syscall surface
 * (ABI negotiation, logging, process, memory, IPC, capabilities) and
 * reports failures as an exit-code bitmask. The kernel asserts
 * exit_code == 0. Each bit maps to one acceptance gate. */

#define FAIL_BIT(n) (1u << (n))

static radish_ipc_header_t make_header(uint16_t type, uint32_t length,
                                       uint64_t request_id)
{
    radish_ipc_header_t header;
    header.version = RADISH_IPC_VERSION;
    header.type = type;
    header.length = length;
    header.request_id = request_id;
    header.cap_handle = 0;
    header.flags = 0;
    return header;
}

int main(void)
{
    unsigned failures = 0;
    long result;

    /* --- ABI negotiation --- */
    radish_abi_info_t info;
    result = radish_abi_version(&info, RADISH_ABI_VERSION);
    if (result != RADISH_OK || info.version != RADISH_ABI_VERSION ||
        info.syscall_count != RADISH_SYSCALL_COUNT || info.flags != 0)
        failures |= FAIL_BIT(0);
    result = radish_abi_version(&info, 0);
    if (result != RADISH_ERR_VERSION) failures |= FAIL_BIT(1);

    /* --- process identity and logging --- */
    long pid = radish_process_id();
    if (pid <= 0) failures |= FAIL_BIT(2);
    result = radish_log(RADISH_LOG_INFO, "usermode_test: ring3 online", 28);
    if (result != RADISH_OK) failures |= FAIL_BIT(3);
    result = radish_log(9u, "bad level", 9);
    if (result != RADISH_ERR_INVALID) failures |= FAIL_BIT(4);

    /* --- unknown syscall rejected with a negative code --- */
    result = radish_syscall(99, 0, 0, 0, 0, 0, 0);
    if (result != RADISH_ERR_UNSUPPORTED) failures |= FAIL_BIT(5);

    /* --- memory --- */
    radish_mem_region_t region;
    region.address = 0;
    region.size = 8192;
    region.flags = RADISH_MEM_READ | RADISH_MEM_WRITE;
    region.reserved = 0;
    result = radish_mem_map(&region);
    if (result != RADISH_OK || region.address < RADISH_USER_MMAP_BASE ||
        (region.address & 0xfffu) != 0 || region.size != 8192)
        failures |= FAIL_BIT(6);
    else {
        volatile uint64_t *words = (volatile uint64_t *)(uintptr_t)region.address;
        words[0] = 0x1122334455667788ull;
        words[1023] = 0xdeadbeefcafebull;
        if (words[0] != 0x1122334455667788ull || words[1023] != 0xdeadbeefcafebull)
            failures |= FAIL_BIT(7);
        /* Unmapped user pointer must be rejected, not crash. */
        result = radish_mem_map((radish_mem_region_t *)(uintptr_t)0x1000u);
        if (result != RADISH_ERR_FAULT) failures |= FAIL_BIT(8);
        region.reserved = 1;
        result = radish_mem_map(&region);
        if (result != RADISH_ERR_INVALID) failures |= FAIL_BIT(9);
        region.reserved = 0;
        result = radish_mem_unmap(region.address, region.size);
        if (result != RADISH_OK) failures |= FAIL_BIT(10);
        result = radish_mem_unmap(region.address, region.size);
        if (result != RADISH_ERR_NOT_FOUND) failures |= FAIL_BIT(11);
    }

    /* --- IPC endpoints --- */
    long endpoint = radish_endpoint_create(0);
    if (endpoint <= 0) failures |= FAIL_BIT(12);
    radish_handle_t endpoint_handle = (radish_handle_t)endpoint;

    radish_ipc_header_t outbound = make_header(7u, 0, 0xabcdef01u);
    result = radish_ipc_send(endpoint_handle, &outbound, RADISH_IPC_HEADER_SIZE,
                             RADISH_IPC_NONBLOCK, RADISH_HANDLE_INVALID, 0);
    if (result != RADISH_IPC_HEADER_SIZE) failures |= FAIL_BIT(13);

    radish_ipc_header_t inbound;
    result = radish_ipc_recv(endpoint_handle, &inbound, sizeof(inbound),
                             RADISH_IPC_NONBLOCK);
    if (result != RADISH_IPC_HEADER_SIZE || inbound.version != RADISH_IPC_VERSION ||
        inbound.type != 7u || inbound.request_id != 0xabcdef01u ||
        inbound.cap_handle != RADISH_HANDLE_INVALID)
        failures |= FAIL_BIT(14);

    result = radish_ipc_recv(endpoint_handle, &inbound, sizeof(inbound),
                             RADISH_IPC_NONBLOCK);
    if (result != RADISH_ERR_AGAIN) failures |= FAIL_BIT(15);

    /* Length/header mismatch and unknown flags are rejected. */
    outbound.length = 4u;
    result = radish_ipc_send(endpoint_handle, &outbound, RADISH_IPC_HEADER_SIZE,
                             RADISH_IPC_NONBLOCK, RADISH_HANDLE_INVALID, 0);
    if (result != RADISH_ERR_INVALID) failures |= FAIL_BIT(16);
    outbound.length = 0u;
    result = radish_ipc_send(endpoint_handle, &outbound, RADISH_IPC_HEADER_SIZE,
                             0x40u, RADISH_HANDLE_INVALID, 0);
    if (result != RADISH_ERR_INVALID) failures |= FAIL_BIT(17);

    /* --- capabilities: derive, query, rights enforcement, revoke --- */
    radish_handle_t send_only = RADISH_HANDLE_INVALID;
    result = radish_cap_derive(endpoint_handle, RADISH_RIGHT_SEND, &send_only);
    if (result != RADISH_OK || send_only == RADISH_HANDLE_INVALID)
        failures |= FAIL_BIT(18);

    radish_cap_info_t cap_info;
    result = radish_cap_query(send_only, &cap_info);
    if (result != RADISH_OK || cap_info.type != RADISH_OBJECT_ENDPOINT ||
        cap_info.rights != RADISH_RIGHT_SEND ||
        cap_info.state != RADISH_CAP_STATE_VALID || cap_info.reserved != 0)
        failures |= FAIL_BIT(19);

    /* Escalation beyond the source rights is denied. */
    radish_handle_t escalated = RADISH_HANDLE_INVALID;
    result = radish_cap_derive(endpoint_handle,
                               RADISH_RIGHT_SEND | RADISH_RIGHT_QUERY,
                               &escalated);
    if (result != RADISH_ERR_DENIED) failures |= FAIL_BIT(20);

    /* Unknown right bits are invalid. */
    result = radish_cap_derive(endpoint_handle, 0x10u, &escalated);
    if (result != RADISH_ERR_INVALID) failures |= FAIL_BIT(21);

    /* SEND-only capability cannot receive. */
    result = radish_ipc_recv(send_only, &inbound, sizeof(inbound),
                             RADISH_IPC_NONBLOCK);
    if (result != RADISH_ERR_DENIED) failures |= FAIL_BIT(22);

    /* ...but it can send (the earlier message was consumed). */
    result = radish_ipc_send(send_only, &outbound, RADISH_IPC_HEADER_SIZE,
                             RADISH_IPC_NONBLOCK, RADISH_HANDLE_INVALID, 0);
    if (result != RADISH_IPC_HEADER_SIZE) failures |= FAIL_BIT(23);

    /* Revocation invalidates the handle immediately. */
    result = radish_cap_revoke(send_only);
    if (result != RADISH_OK) failures |= FAIL_BIT(24);
    result = radish_cap_query(send_only, &cap_info);
    if (result != RADISH_ERR_BAD_HANDLE) failures |= FAIL_BIT(25);
    result = radish_ipc_send(send_only, &outbound, RADISH_IPC_HEADER_SIZE,
                             RADISH_IPC_NONBLOCK, RADISH_HANDLE_INVALID, 0);
    if (result != RADISH_ERR_BAD_HANDLE) failures |= FAIL_BIT(26);

    result = radish_cap_revoke(RADISH_HANDLE_INVALID);
    if (result != RADISH_ERR_BAD_HANDLE) failures |= FAIL_BIT(27);

    /* --- handle lifecycle --- */
    result = radish_handle_close(endpoint_handle);
    if (result != RADISH_OK) failures |= FAIL_BIT(28);
    result = radish_handle_close(endpoint_handle);
    if (result != RADISH_ERR_BAD_HANDLE) failures |= FAIL_BIT(29);
    result = radish_ipc_send(endpoint_handle, &outbound, RADISH_IPC_HEADER_SIZE,
                             RADISH_IPC_NONBLOCK, RADISH_HANDLE_INVALID, 0);
    if (result != RADISH_ERR_BAD_HANDLE) failures |= FAIL_BIT(30);

    /* --- yield keeps the process alive --- */
    result = radish_yield();
    if (result != RADISH_OK) failures |= FAIL_BIT(31);

    if (failures == 0) {
        (void)radish_log(RADISH_LOG_INFO,
                         "RADISHOS:M5:USERMODE:PASS", 26);
    } else {
        (void)radish_log(RADISH_LOG_ERROR, "usermode_test failures bit=0x", 30);
    }
    return (int)failures;
}

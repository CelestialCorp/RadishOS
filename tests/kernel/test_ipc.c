#include <stdbool.h>
#include <stdint.h>

#include "debug/log.h"
#include "debug/format.h"
#include "debug/serial.h"
#include "ipc/endpoint.h"
#include "proc/elf.h"
#include "proc/process.h"
#include "proc/scheduler.h"
#include "proc/sync.h"
#include "test.h"
#include <abi/ipc.h>
#include <abi/syscall.h>
#include <abi/version.h>
#include <shared/protocol.h>

#include "test_ipc.h"
#include "usermode_images.h"

/* M5c acceptance: bounded endpoint queue semantics (capacity, FIFO,
 * closed) at kernel level plus a full cross-process blocking round
 * trip between two ring-3 programs sharing one endpoint. */

static endpoint_t *make_endpoint(void)
{
    endpoint_t *endpoint = endpoint_create();
    if (endpoint == 0) kernel_test_fail(0x90u);
    return endpoint;
}

static void fill_message(endpoint_message_t *message, uint8_t tag)
{
    radish_ipc_header_t header;
    header.version = RADISH_IPC_VERSION;
    header.type = 1u;
    header.length = 1u;
    header.request_id = tag;
    header.cap_handle = RADISH_HANDLE_INVALID;
    header.flags = 0;
    message->header = header;
    for (uint32_t i = 0; i < RADISH_IPC_PAYLOAD_MAX; ++i)
        message->payload[i] = (uint8_t)(tag + i);
    message->capability = 0;
}

static void test_queue_units(void)
{
    endpoint_t *endpoint = make_endpoint();
    endpoint_message_t message;
    fill_message(&message, 0x10u);

    if (!endpoint_header_valid(&message.header, RADISH_IPC_HEADER_SIZE + 1u))
        kernel_test_fail(0x91u);
    if (endpoint_header_valid(&message.header, RADISH_IPC_HEADER_SIZE))
        kernel_test_fail(0x92u);
    radish_ipc_header_t bad = message.header;
    bad.version = 99u;
    if (endpoint_header_valid(&bad, RADISH_IPC_HEADER_SIZE + 1u))
        kernel_test_fail(0x93u);
    bad = message.header;
    bad.flags = 0x1u; /* reserved bits must be rejected */
    if (endpoint_header_valid(&bad, RADISH_IPC_HEADER_SIZE + 1u))
        kernel_test_fail(0x94u);

    /* Fill the bounded queue to capacity; one more send must refuse. */
    for (uint32_t i = 0; i < RADISH_IPC_QUEUE_DEPTH; ++i) {
        fill_message(&message, (uint8_t)(0x20u + i));
        if (!endpoint_enqueue(endpoint, &message)) kernel_test_fail(0x95u);
    }
    if (endpoint_count(endpoint) != RADISH_IPC_QUEUE_DEPTH)
        kernel_test_fail(0x96u);
    fill_message(&message, 0x99u);
    if (endpoint_enqueue(endpoint, &message)) kernel_test_fail(0x97u);

    /* FIFO order and payload integrity on dequeue. */
    endpoint_message_t out;
    for (uint32_t i = 0; i < RADISH_IPC_QUEUE_DEPTH; ++i) {
        if (!endpoint_dequeue(endpoint, &out)) kernel_test_fail(0x98u);
        if (out.header.request_id != (uint64_t)(0x20u + i))
            kernel_test_fail(0x99u);
        if (out.payload[0] != (uint8_t)(0x20u + i)) kernel_test_fail(0x9au);
    }
    if (endpoint_dequeue(endpoint, &out)) kernel_test_fail(0x9bu);
    if (endpoint_count(endpoint) != 0u) kernel_test_fail(0x9cu);

    /* Closed endpoint refuses both directions. */
    endpoint_close(endpoint);
    fill_message(&message, 0x30u);
    if (endpoint_enqueue(endpoint, &message)) kernel_test_fail(0x9du);
    if (endpoint_dequeue(endpoint, &out)) kernel_test_fail(0x9eu);
    if (!endpoint_is_closed(endpoint)) kernel_test_fail(0x9fu);

    kernel_object_unref(&endpoint->object);
    log_info("M5 endpoint queue/closed units passed");
    serial_write("RADISHOS:M5:IPC_QUEUE:PASS\n");
}

/* Start two ring-3 programs on one endpoint, wait for both to exit
 * with code0. Grants are installed before start, so both processes
 * see the channel at RADISH_BOOT_HANDLE_FIRST. */
static void run_pair(const uint8_t *first, size_t first_size,
                     const uint8_t *second, size_t second_size,
                     endpoint_t *requests, endpoint_t *replies,
                     uint32_t code_base)
{
    process_t *a = process_create_user();
    process_t *b = process_create_user();
    if (a == 0 || b == 0) kernel_test_fail(code_base);
    uint64_t entry_a = 0, entry_b = 0;
    if (!process_load_elf(a, first, first_size, &entry_a))
        kernel_test_fail(code_base + 1u);
    if (!process_load_elf(b, second, second_size, &entry_b))
        kernel_test_fail(code_base + 2u);
    uint64_t stack_a = process_map_anonymous(
        a, RADISH_USER_STACK_TOP - RADISH_USER_STACK_SIZE,
        (uint32_t)(RADISH_USER_STACK_SIZE / 4096u),
        RADISH_MEM_READ | RADISH_MEM_WRITE);
    if (stack_a != RADISH_USER_STACK_TOP - RADISH_USER_STACK_SIZE)
        kernel_test_fail(code_base + 3u);
    uint64_t stack_b = process_map_anonymous(
        b, RADISH_USER_STACK_TOP - RADISH_USER_STACK_SIZE,
        (uint32_t)(RADISH_USER_STACK_SIZE / 4096u),
        RADISH_MEM_READ | RADISH_MEM_WRITE);
    if (stack_b != RADISH_USER_STACK_TOP - RADISH_USER_STACK_SIZE)
        kernel_test_fail(code_base + 4u);
    if (!process_set_image(a, entry_a, RADISH_USER_STACK_TOP))
        kernel_test_fail(code_base + 5u);
    if (!process_set_image(b, entry_b, RADISH_USER_STACK_TOP))
        kernel_test_fail(code_base + 6u);
    /* Both processes get both channels: requests=0x101, replies=0x102. */
    if (!process_grant_capability(a, &requests->object,
                                  RADISH_RIGHT_SEND | RADISH_RIGHT_RECV |
                                      RADISH_RIGHT_DELEGATE))
        kernel_test_fail(code_base + 7u);
    if (!process_grant_capability(a, &replies->object,
                                  RADISH_RIGHT_SEND | RADISH_RIGHT_RECV |
                                      RADISH_RIGHT_DELEGATE))
        kernel_test_fail(code_base + 16u);
    if (!process_grant_capability(b, &requests->object,
                                  RADISH_RIGHT_SEND | RADISH_RIGHT_RECV |
                                      RADISH_RIGHT_DELEGATE))
        kernel_test_fail(code_base + 8u);
    if (!process_grant_capability(b, &replies->object,
                                  RADISH_RIGHT_SEND | RADISH_RIGHT_RECV |
                                      RADISH_RIGHT_DELEGATE))
        kernel_test_fail(code_base + 17u);
    if (!process_start(a)) kernel_test_fail(code_base + 9u);
    if (!process_start(b)) kernel_test_fail(code_base + 10u);

    /* Fail fast: check each process as soon as it exits so a broken
     * peer cannot turn a clean failure into a timeout. */
    int64_t code_a = -1, code_b = -1;
    process_reason_t reason_a = PROCESS_REASON_NONE, reason_b = PROCESS_REASON_NONE;
    if (!process_wait_exit(a, &code_a, &reason_a))
        kernel_test_fail(code_base + 11u);
    if (code_a != 0 || reason_a != PROCESS_REASON_EXIT)
        kernel_test_fail(code_base + 13u);
    if (!process_wait_exit(b, &code_b, &reason_b))
        kernel_test_fail(code_base + 12u);
    if (code_b != 0 || reason_b != PROCESS_REASON_EXIT)
        kernel_test_fail(code_base + 14u);
    if (!process_destroy(a) || !process_destroy(b))
        kernel_test_fail(code_base + 15u);
}

static void test_cross_process_ipc(void)
{
    endpoint_t *requests = make_endpoint();
    endpoint_t *replies = make_endpoint();
    run_pair(ipc_sender_elf_start,
             (size_t)(ipc_sender_elf_end - ipc_sender_elf_start),
             ipc_receiver_elf_start,
             (size_t)(ipc_receiver_elf_end - ipc_receiver_elf_start),
             requests, replies, 0xa0u);
    kernel_object_unref(&requests->object);
    kernel_object_unref(&replies->object);
    log_info("M5 cross-process IPC round trip passed");
    serial_write("RADISHOS:M5:IPC_XPROC:PASS\n");
}

void kernel_ipc_test_run(void)
{
    log_info("M5 cross-process IPC tests begin");
    test_queue_units();
    test_cross_process_ipc();
    log_info("M5 cross-process IPC tests passed");
}

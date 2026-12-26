#include <stdint.h>

#include "debug/serial.h"
#include "initrd/initrd.h"
#include "proc/elf.h"
#include "proc/process.h"
#include "proc/process_manager.h"
#include "test.h"
#include <abi/capability.h>
#include <abi/syscall.h>

void kernel_process_lifecycle_test_run(void)
{
    uint64_t image_size = 0u;
    const uint8_t *image =
        initrd_lookup_file("test/process-lifecycle", &image_size);
    if (image == 0 || image_size == 0u) kernel_test_fail(0xf0u);

    process_t *test_process = process_create_user();
    if (test_process == 0) kernel_test_fail(0xf1u);
    uint64_t entry = 0u;
    if (!process_load_elf(test_process, image, (size_t)image_size, &entry))
        kernel_test_fail(0xf2u);
    uint64_t stack = process_map_anonymous(
        test_process, RADISH_USER_STACK_TOP - RADISH_USER_STACK_SIZE,
        (uint32_t)(RADISH_USER_STACK_SIZE / 4096u),
        RADISH_MEM_READ | RADISH_MEM_WRITE);
    if (stack != RADISH_USER_STACK_TOP - RADISH_USER_STACK_SIZE)
        kernel_test_fail(0xf3u);
    if (!process_set_image(test_process, entry, RADISH_USER_STACK_TOP))
        kernel_test_fail(0xf4u);

    kernel_object_t *manager = process_manager_object();
    if (manager == 0 ||
        !process_grant_capability(test_process, manager, RADISH_RIGHT_SPAWN) ||
        !process_grant_capability(test_process, manager,
                                  RADISH_RIGHT_DELEGATE))
        kernel_test_fail(0xf5u);
    if (!process_start(test_process)) kernel_test_fail(0xf6u);

    int64_t exit_code = 0;
    process_reason_t reason = PROCESS_REASON_NONE;
    if (!process_wait_exit(test_process, &exit_code, &reason))
        kernel_test_fail(0xf7u);
    if (exit_code != 0 || reason != PROCESS_REASON_EXIT)
        kernel_test_fail(0xf8u);
    if (!process_destroy(test_process)) kernel_test_fail(0xf9u);
    serial_write("RADISHOS:M6:PROCESS_LIFECYCLE:PASS\n");
}

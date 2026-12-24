#ifndef RADISHOS_TEST_USERMODE_IMAGES_H
#define RADISHOS_TEST_USERMODE_IMAGES_H

#include <stdint.h>

/* Embedded ring-3 programs (tests/kernel/usermode_images.S). */
extern const uint8_t usermode_test_elf_start[], usermode_test_elf_end[];
extern const uint8_t fault_kernel_elf_start[], fault_kernel_elf_end[];
extern const uint8_t fault_null_elf_start[], fault_null_elf_end[];
extern const uint8_t fault_write_elf_start[], fault_write_elf_end[];
extern const uint8_t ipc_sender_elf_start[], ipc_sender_elf_end[];
extern const uint8_t ipc_receiver_elf_start[], ipc_receiver_elf_end[];
extern const uint8_t cap_owner_elf_start[], cap_owner_elf_end[];
extern const uint8_t cap_receiver_elf_start[], cap_receiver_elf_end[];

#endif /* RADISHOS_TEST_USERMODE_IMAGES_H */

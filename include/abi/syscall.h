#ifndef RADISHOS_ABI_SYSCALL_H
#define RADISHOS_ABI_SYSCALL_H

/* RadishOS native ABI v1 — syscall numbers and calling convention.
 *
 * Calling convention (ADR 0011, docs/spec/abi.md):
 *   RAX            syscall number (in), result / -RADISH_ERR_* (out)
 *   RDI RSI RDX R10 R8 R9   arguments 1..6
 *   RCX, R11       clobbered by SYSCALL/SYSRETQ (return RIP / RFLAGS)
 *
 * Entry uses SYSCALL; the return path validates RIP, RSP and RFLAGS
 * before SYSRETQ and terminates the process if they are unsafe.
 * No syscall dereferences a user pointer without uaccess validation.
 */

#include <abi/types.h>
#include <abi/version.h>

#define RADISH_SYSCALL_ABI_VERSION 0u
#define RADISH_SYSCALL_LOG 1u
#define RADISH_SYSCALL_PROCESS_EXIT 2u
#define RADISH_SYSCALL_PROCESS_ID 3u
#define RADISH_SYSCALL_YIELD 4u
#define RADISH_SYSCALL_MEM_MAP 5u
#define RADISH_SYSCALL_MEM_UNMAP 6u
#define RADISH_SYSCALL_IPC_ENDPOINT_CREATE 7u
#define RADISH_SYSCALL_IPC_SEND 8u
#define RADISH_SYSCALL_IPC_RECV 9u
#define RADISH_SYSCALL_HANDLE_CLOSE 10u
#define RADISH_SYSCALL_CAP_DERIVE 11u
#define RADISH_SYSCALL_CAP_REVOKE 12u
#define RADISH_SYSCALL_CAP_QUERY 13u
#define RADISH_SYSCALL_DEVICE_QUERY 14u
#define RADISH_SYSCALL_DEVICE_ENUMERATE 15u
#define RADISH_SYSCALL_PROCESS_SPAWN 16u
#define RADISH_SYSCALL_PROCESS_WAIT 17u
#define RADISH_SYSCALL_CONSOLE_READ 18u
#define RADISH_SYSCALL_COUNT 19u

/* radish_syscall_log levels */
#define RADISH_LOG_DEBUG 0u
#define RADISH_LOG_INFO 1u
#define RADISH_LOG_WARN 2u
#define RADISH_LOG_ERROR 3u

/* radish_syscall_mem_map flags */
#define RADISH_MEM_READ 0x1u
#define RADISH_MEM_WRITE 0x2u
#define RADISH_MEM_EXEC 0x4u
#define RADISH_MEM_MAP_FLAGS_MASK 0x7u

/* radish_syscall_ipc_send/recv flags */
#define RADISH_IPC_NONBLOCK 0x1u

#define RADISH_CONSOLE_READ_NONBLOCK 0x1u

/* User address-space layout constants (x86-64 ABI v1). */
#define RADISH_USER_HALF_LIMIT 0x0000800000000000ull
#define RADISH_USER_IMAGE_BASE 0x0000000000400000ull
#define RADISH_USER_STACK_TOP 0x00007ffffff00000ull
#define RADISH_USER_STACK_SIZE 0x10000ull /* 64 KiB */
#define RADISH_USER_MMAP_BASE 0x0000000400000000ull

/* Fixed-size argument structures. All reserved fields must be zero. */

typedef struct radish_abi_info {
    radish_u32 version;    /* out: negotiated ABI version */
    radish_u32 flags;      /* out: reserved, zero */
    radish_u64 syscall_count; /* out: RADISH_SYSCALL_COUNT of this build */
} radish_abi_info_t;

typedef struct radish_mem_region {
    radish_u64 address; /* in/out: map hint or mapped base (page aligned) */
    radish_u64 size;    /* in: bytes (rounded up to a page); out: mapped size */
    radish_u32 flags;   /* RADISH_MEM_* */
    radish_u32 reserved; /* must be 0 */
} radish_mem_region_t;

typedef struct radish_device_info {
    radish_u32 type;     /* RADISH_DEVICE_* (shared/protocol.h) */
    radish_u32 flags;    /* device flags, reserved zero */
    radish_u64 block_size;  /* logical block size, 0 if not a block device */
    radish_u64 block_count; /* total blocks, 0 if not a block device */
} radish_device_info_t;

/* Entry di enumerazione device restituita da DEVICE_ENUMERATE.
 * Il campo type usa i valori RADISH_DEVICE_* di shared/protocol.h. */
typedef struct radish_device_entry {
    radish_u32 type;           /* RADISH_DEVICE_* */
    radish_u32 flags;          /* riservato, zero */
    radish_u64 block_size;     /* per block device */
    radish_u64 block_count;    /* per block device */
    /* Identificazione PCI (quando applicabile). */
    radish_u8  pci_bus;
    radish_u8  pci_device;
    radish_u8  pci_function;
    radish_u8  pci_pad;
    radish_u16 pci_vendor_id;
    radish_u16 pci_device_id;
    radish_u8  pci_class_code;
    radish_u8  pci_subclass;
    radish_u8  pad0[2];
    /* Indirizzi BAR (fisici), fino a 6. */
    radish_u64 bar[6];
    /* GSI/IRQ associato (quando noto). */
    radish_u32 gsi;
    radish_u32 pad1;
} radish_device_entry_t;

/* PROCESS_SPAWN image source: initrd path only.  The reserved fields
 * are ABI v1 validation fields and must all be zero. */
typedef struct radish_spawn_info {
    radish_u64 image_path_pointer;
    radish_u64 image_path_length;
    radish_handle_t process_manager_handle;
    radish_u32 reserved0;
    radish_u64 reserved1;
    radish_u64 reserved2;
    radish_u64 reserved3;
} radish_spawn_info_t;

/* PROCESS_WAIT result.  `reason` uses PROCESS_REASON_* below. */
#define RADISH_PROCESS_REASON_NONE 0u
#define RADISH_PROCESS_REASON_EXIT 1u
#define RADISH_PROCESS_REASON_FAULT 2u
#define RADISH_PROCESS_REASON_UNSAFE 3u

#define RADISH_PROCESS_WAIT_COLLECT 0x0u
#define RADISH_PROCESS_WAIT_NONBLOCK 0x1u
#define RADISH_PROCESS_WAIT_FLAGS_MASK 0x1u

typedef struct radish_wait_info {
    radish_u64 pid;
    radish_i64 exit_code;
    radish_u32 reason;
    radish_u32 reserved0;
    radish_u64 fault_detail;
    radish_u32 state;
    radish_u32 reserved1;
} radish_wait_info_t;

RADISH_ABI_STATIC_ASSERT(sizeof(radish_abi_info_t) == 16, abi_info);
RADISH_ABI_STATIC_ASSERT(sizeof(radish_mem_region_t) == 24, mem_region);
RADISH_ABI_STATIC_ASSERT(sizeof(radish_device_info_t) == 24, device_info);
RADISH_ABI_STATIC_ASSERT(sizeof(radish_device_entry_t) == 96, device_entry);
RADISH_ABI_STATIC_ASSERT(sizeof(radish_spawn_info_t) == 48, spawn_info);
RADISH_ABI_STATIC_ASSERT(sizeof(radish_wait_info_t) == 40, wait_info);

#endif /* RADISHOS_ABI_SYSCALL_H */

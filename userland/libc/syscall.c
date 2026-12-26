#include "radish.h"

#undef radish_ipc_recv

long radish_syscall(long number, long a1, long a2, long a3, long a4, long a5,
                    long a6)
{
    long result;
    register long argument4 __asm__("r10") = a4;
    register long argument5 __asm__("r8") = a5;
    register long argument6 __asm__("r9") = a6;
    __asm__ volatile("syscall"
                     : "=a"(result)
                     : "a"(number), "D"(a1), "S"(a2), "d"(a3), "r"(argument4),
                       "r"(argument5), "r"(argument6)
                     : "rcx", "r11", "memory");
    return result;
}

long radish_abi_version(radish_abi_info_t *info, unsigned long requested)
{
    return radish_syscall(RADISH_SYSCALL_ABI_VERSION, (long)(uintptr_t)info,
                          (long)requested, 0, 0, 0, 0);
}

long radish_log(unsigned long level, const char *text, unsigned long length)
{
    return radish_syscall(RADISH_SYSCALL_LOG, (long)level,
                          (long)(uintptr_t)text, (long)length, 0, 0, 0);
}

long radish_process_exit(long code)
{
    return radish_syscall(RADISH_SYSCALL_PROCESS_EXIT, code, 0, 0, 0, 0, 0);
}

long radish_process_id(void)
{
    return radish_syscall(RADISH_SYSCALL_PROCESS_ID, 0, 0, 0, 0, 0, 0);
}

long radish_yield(void)
{
    return radish_syscall(RADISH_SYSCALL_YIELD, 0, 0, 0, 0, 0, 0);
}

long radish_process_spawn(radish_spawn_info_t *info)
{
    return radish_syscall(RADISH_SYSCALL_PROCESS_SPAWN,
                          (long)(uintptr_t)info, 0, 0, 0, 0, 0);
}

long radish_process_wait(radish_u64 pid, radish_wait_info_t *info)
{
    return radish_process_wait_flags(pid, RADISH_PROCESS_WAIT_COLLECT, info);
}

long radish_process_wait_flags(radish_u64 pid, radish_u64 flags,
                               radish_wait_info_t *info)
{
    return radish_syscall(RADISH_SYSCALL_PROCESS_WAIT, (long)pid, (long)flags,
                          (long)(uintptr_t)info, 0, 0, 0);
}

long radish_console_read(radish_u8 *character, radish_u64 flags)
{
    return radish_syscall(RADISH_SYSCALL_CONSOLE_READ,
                          (long)(uintptr_t)character, (long)flags,
                          0, 0, 0, 0);
}

long radish_mem_map(radish_mem_region_t *region)
{
    return radish_syscall(RADISH_SYSCALL_MEM_MAP, (long)(uintptr_t)region, 0, 0,
                          0, 0, 0);
}

long radish_mem_unmap(unsigned long address, unsigned long size)
{
    return radish_syscall(RADISH_SYSCALL_MEM_UNMAP, (long)address, (long)size, 0,
                          0, 0, 0);
}

long radish_endpoint_create(unsigned long flags)
{
    return radish_syscall(RADISH_SYSCALL_IPC_ENDPOINT_CREATE, (long)flags, 0, 0,
                          0, 0, 0);
}

long radish_ipc_send(radish_handle_t handle, const void *message,
                     unsigned long length, unsigned long flags,
                     radish_handle_t cap_handle, unsigned long cap_rights)
{
    return radish_syscall(RADISH_SYSCALL_IPC_SEND, (long)handle,
                          (long)(uintptr_t)message, (long)length, (long)flags,
                          (long)cap_handle, (long)cap_rights);
}

long radish_ipc_recv(radish_handle_t handle, void *buffer, unsigned long length,
                     unsigned long flags)
{
    return radish_syscall(RADISH_SYSCALL_IPC_RECV, (long)handle,
                          (long)(uintptr_t)buffer, (long)length, (long)flags, 0,
                          0);
}

long radish_ipc_recv_from(radish_handle_t handle, void *buffer,
                          unsigned long length, unsigned long flags,
                          radish_u64 *sender_pid_out)
{
    return radish_syscall(RADISH_SYSCALL_IPC_RECV, (long)handle,
                          (long)(uintptr_t)buffer, (long)length, (long)flags,
                          (long)(uintptr_t)sender_pid_out, 0);
}

long radish_ipc_recv_with_pid_compat(radish_handle_t handle, void *buffer,
                                     unsigned long length, unsigned long flags,
                                     unsigned long sender_pid_ptr)
{
    return radish_syscall(RADISH_SYSCALL_IPC_RECV, (long)handle,
                          (long)(uintptr_t)buffer, (long)length, (long)flags,
                          (long)sender_pid_ptr, 0);
}

long radish_handle_close(radish_handle_t handle)
{
    return radish_syscall(RADISH_SYSCALL_HANDLE_CLOSE, (long)handle, 0, 0, 0, 0,
                          0);
}

long radish_cap_derive(radish_handle_t handle, unsigned long rights,
                       radish_handle_t *out_handle)
{
    return radish_syscall(RADISH_SYSCALL_CAP_DERIVE, (long)handle, (long)rights,
                          (long)(uintptr_t)out_handle, 0, 0, 0);
}

long radish_cap_revoke(radish_handle_t handle)
{
    return radish_syscall(RADISH_SYSCALL_CAP_REVOKE, (long)handle, 0, 0, 0, 0,
                          0);
}

long radish_cap_query(radish_handle_t handle, radish_cap_info_t *info)
{
    return radish_syscall(RADISH_SYSCALL_CAP_QUERY, (long)handle,
                          (long)(uintptr_t)info, 0, 0, 0, 0);
}

long radish_device_query(radish_handle_t handle, radish_device_info_t *info)
{
    return radish_syscall(RADISH_SYSCALL_DEVICE_QUERY, (long)handle,
                          (long)(uintptr_t)info, 0, 0, 0, 0);
}

long radish_device_enumerate(radish_device_entry_t *entries,
                             unsigned long max_entries)
{
    return radish_syscall(RADISH_SYSCALL_DEVICE_ENUMERATE,
                          (long)(uintptr_t)entries, (long)max_entries,
                          0, 0, 0, 0);
}

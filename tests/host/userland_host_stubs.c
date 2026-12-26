/* Host stubs for the userland libc surface used by the M6 servers
 * when their object files are linked into host test binaries
 * (tests/integration/test_vfs.c, test_supervisor.c).
 *
 * The real userland/libc cannot be linked on a Linux/macOS host: its
 * radish_syscall executes the raw `syscall` instruction with RadishOS
 * numbers (syscall 1 is coincidentally Linux write(2), others are
 * unrelated Linux calls) and its stdlib interposes exit/malloc,
 * which segfaults host processes at startup/teardown. These stubs
 * make the boundary explicit instead: logging goes to stderr and
 * every kernel-touching operation returns RADISH_ERR_UNSUPPORTED.
 * Host tests must therefore only exercise pure logic (node/mount
 * trees, fd tables with explicit PIDs, service state machines);
 * IPC behaviour belongs to the QEMU kernel tests. */
#include "radish.h"

#include <abi/errors.h>
#include <stdio.h>
#include <stdlib.h>

#undef radish_ipc_recv

long radish_log(unsigned long level, const char *text, unsigned long length)
{
    (void)level;
    if (text == 0) return RADISH_ERR_INVALID;
    fwrite(text, 1u, length, stderr);
    return RADISH_OK;
}

long radish_process_exit(long code)
{
    fprintf(stderr, "[host-stub] radish_process_exit(%ld)\n", code);
    fflush(stderr);
    _Exit(code == 0 ? 0 : 1);
}

long radish_yield(void)
{
    return RADISH_OK;
}

long radish_endpoint_create(unsigned long flags)
{
    (void)flags;
    return RADISH_ERR_UNSUPPORTED;
}

long radish_ipc_send(radish_handle_t handle, const void *message,
                     unsigned long length, unsigned long flags,
                     radish_handle_t cap_handle, unsigned long cap_rights)
{
    (void)handle; (void)message; (void)length; (void)flags;
    (void)cap_handle; (void)cap_rights;
    return RADISH_ERR_UNSUPPORTED;
}

long radish_ipc_recv(radish_handle_t handle, void *buffer,
                     unsigned long length, unsigned long flags)
{
    (void)handle; (void)buffer; (void)length; (void)flags;
    return RADISH_ERR_UNSUPPORTED;
}

long radish_ipc_recv_from(radish_handle_t handle, void *buffer,
                          unsigned long length, unsigned long flags,
                          radish_u64 *sender_pid_out)
{
    (void)handle; (void)buffer; (void)length; (void)flags;
    (void)sender_pid_out;
    return RADISH_ERR_UNSUPPORTED;
}

long radish_ipc_recv_with_pid_compat(radish_handle_t handle, void *buffer,
                                     unsigned long length,
                                     unsigned long flags,
                                     unsigned long sender_pid_ptr)
{
    (void)handle; (void)buffer; (void)length; (void)flags;
    (void)sender_pid_ptr;
    return RADISH_ERR_UNSUPPORTED;
}

long radish_handle_close(radish_handle_t handle)
{
    (void)handle;
    return RADISH_ERR_UNSUPPORTED;
}

long radish_cap_query(radish_handle_t handle, radish_cap_info_t *info)
{
    (void)handle; (void)info;
    return RADISH_ERR_UNSUPPORTED;
}

long radish_process_spawn(radish_spawn_info_t *info)
{
    (void)info;
    return RADISH_ERR_UNSUPPORTED;
}

long radish_process_wait_flags(radish_u64 pid, radish_u64 flags,
                               radish_wait_info_t *info)
{
    (void)pid; (void)flags; (void)info;
    return RADISH_ERR_UNSUPPORTED;
}

long radish_process_wait(radish_u64 pid, radish_wait_info_t *info)
{
    return radish_process_wait_flags(pid, RADISH_PROCESS_WAIT_COLLECT, info);
}

long radish_console_read(radish_u8 *character, radish_u64 flags)
{
    (void)character; (void)flags;
    return RADISH_ERR_UNSUPPORTED;
}

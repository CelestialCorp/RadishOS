#ifndef RADISH_USERLAND_LIBC_RADISH_H
#define RADISH_USERLAND_LIBC_RADISH_H

/* Minimal freestanding C library for RadishOS userland (M5).
 * Everything routes through the native ABI syscall interface; the
 * "standard" subset is deliberately small and POSIX-free. */

#include <abi/capability.h>
#include <abi/errors.h>
#include <abi/ipc.h>
#include <abi/syscall.h>
#include <abi/types.h>
#include <abi/version.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* --- raw syscall --- */
long radish_syscall(long number, long a1, long a2, long a3, long a4, long a5,
                    long a6);

/* --- ABI / process / logging --- */
long radish_abi_version(radish_abi_info_t *info, unsigned long requested);
long radish_log(unsigned long level, const char *text, unsigned long length);
long radish_process_exit(long code);
long radish_process_id(void);
long radish_yield(void);
long radish_process_spawn(radish_spawn_info_t *info);
long radish_process_wait(radish_u64 pid, radish_wait_info_t *info);
long radish_process_wait_flags(radish_u64 pid, radish_u64 flags,
                               radish_wait_info_t *info);
long radish_console_read(radish_u8 *character, radish_u64 flags);

/* --- memory --- */
long radish_mem_map(radish_mem_region_t *region);
long radish_mem_unmap(unsigned long address, unsigned long size);

/* --- IPC / capabilities --- */
long radish_endpoint_create(unsigned long flags);
long radish_ipc_send(radish_handle_t handle, const void *message,
                     unsigned long length, unsigned long flags,
                     radish_handle_t cap_handle, unsigned long cap_rights);
long radish_ipc_recv(radish_handle_t handle, void *buffer, unsigned long length,
                     unsigned long flags);
long radish_ipc_recv_from(radish_handle_t handle, void *buffer,
                          unsigned long length, unsigned long flags,
                          radish_u64 *sender_pid_out);
long radish_ipc_recv_with_pid_compat(radish_handle_t handle, void *buffer,
                                     unsigned long length, unsigned long flags,
                                     unsigned long sender_pid_ptr);
/* Preserve older five-argument calls while the four-argument API stays default. */
#define RADISH_IPC_RECV_SELECT(_1, _2, _3, _4, _5, NAME, ...) NAME
#define radish_ipc_recv(...)                                                    \
    RADISH_IPC_RECV_SELECT(__VA_ARGS__, radish_ipc_recv_with_pid_compat,       \
                           radish_ipc_recv, 0)(__VA_ARGS__)
long radish_handle_close(radish_handle_t handle);
long radish_cap_derive(radish_handle_t handle, unsigned long rights,
                       radish_handle_t *out_handle);
long radish_cap_revoke(radish_handle_t handle);
long radish_cap_query(radish_handle_t handle, radish_cap_info_t *info);
long radish_device_query(radish_handle_t handle, radish_device_info_t *info);
long radish_device_enumerate(radish_device_entry_t *entries,
                             unsigned long max_entries);

/* --- string (string.c) --- */
size_t strlen(const char *text);
size_t strnlen(const char *text, size_t limit);
int strcmp(const char *left, const char *right);
int strncmp(const char *left, const char *right, size_t count);
char *strcpy(char *destination, const char *source);
char *strchr(const char *text, int character);

/* --- memory (memory.c) --- */
void *memcpy(void *destination, const void *source, size_t count);
void *memset(void *destination, int value, size_t count);
void *memmove(void *destination, const void *source, size_t count);
int memcmp(const void *left, const void *right, size_t count);

/* --- stdio (stdio.c): console output goes to the kernel log --- */
int putchar(int character);
int puts(const char *text);
int printf(const char *format, ...);
int vprintf(const char *format, va_list arguments);

/* --- stdlib (stdlib.c) --- */
void exit(int status) __attribute__((noreturn));
void abort(void) __attribute__((noreturn));
int atoi(const char *text);
long strtol(const char *text, char **end, int base);
void *malloc(size_t size);
void free(void *pointer);
void *calloc(size_t count, size_t size);

#endif /* RADISH_USERLAND_LIBC_RADISH_H */

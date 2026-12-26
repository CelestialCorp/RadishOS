#ifndef RADISHOS_KERNEL_INITRD_USTAR_H
#define RADISHOS_KERNEL_INITRD_USTAR_H

/* Strict read-only uSTAR view (ADR 0009). This header is shared by
 * the kernel and the host integration test: it must stay free of
 * kernel-only dependencies (only stdint/stdbool/stddef). */

#include <stdbool.h>
#include <stdint.h>

#define RADISH_INITRD_BLOCK_SIZE 512u
#define RADISH_INITRD_MAX_ENTRIES 64u
#define RADISH_INITRD_NAME_MAX 100u

/* Header field offsets (POSIX.1-2001 ustar). */
#define USTAR_OFF_NAME 0u
#define USTAR_OFF_MODE 100u
#define USTAR_OFF_UID 108u
#define USTAR_OFF_GID 116u
#define USTAR_OFF_SIZE 124u
#define USTAR_OFF_MTIME 136u
#define USTAR_OFF_CHKSUM 148u
#define USTAR_OFF_TYPEFLAG 156u
#define USTAR_OFF_LINKNAME 157u
#define USTAR_OFF_MAGIC 257u
#define USTAR_OFF_VERSION 263u
#define USTAR_OFF_UNAME 265u
#define USTAR_OFF_GNAME 297u
#define USTAR_OFF_DEVMAJOR 329u
#define USTAR_OFF_DEVMINOR 337u
#define USTAR_OFF_PREFIX 345u

#define USTAR_TYPE_REGULAR '0'
#define USTAR_TYPE_REGULAR_ALT '\0'
#define USTAR_TYPE_DIRECTORY '5'

typedef struct initrd_entry {
    char name[RADISH_INITRD_NAME_MAX + 1u]; /* NUL-terminated, no trailing '/' */
    uint64_t data_offset;                   /* absolute offset into the blob */
    uint64_t size;                          /* logical file size */
    uint8_t type;                           /* USTAR_TYPE_* */
} initrd_entry_t;

typedef struct initrd_fs {
    const uint8_t *blob; /* points into the caller's read-only buffer */
    uint64_t blob_size;
    initrd_entry_t entries[RADISH_INITRD_MAX_ENTRIES];
    uint32_t count;
} initrd_fs_t;

/* Parse and fully validate a uSTAR archive in [data, data+size).
 * Fails closed on: short/unaligned size, bad magic/version, bad
 * checksum, malformed octal fields, path traversal or absolute
 * names, duplicate names, unsupported types, out-of-bounds or
 * overflowing data ranges, prefix/link usage, and a missing or
 * misplaced two-block terminator. Never reads outside the buffer. */
bool initrd_parse(initrd_fs_t *out, const void *data, uint64_t size);

/* Exact-path lookup of a REGULAR file (directories never match). */
const initrd_entry_t *initrd_lookup_regular(const initrd_fs_t *fs,
                                            const char *path);

#endif /* RADISHOS_KERNEL_INITRD_USTAR_H */

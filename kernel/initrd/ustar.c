#include "ustar.h"

#include <stddef.h>

/* Strict uSTAR parser (ADR 0009). Host-safe: no kernel headers and
 * no libc (freestanding kernel build), so string helpers are local. */

static int ustar_strcmp(const char *a, const char *b)
{
    while (*a != '\0' && *a == *b) {
        ++a;
        ++b;
    }
    return (int)((unsigned char)*a) - (int)((unsigned char)*b);
}

static bool block_is_zero(const uint8_t *block)
{
    for (uint32_t i = 0; i < RADISH_INITRD_BLOCK_SIZE; ++i)
        if (block[i] != 0u) return false;
    return true;
}

static bool field_all_zero(const uint8_t *field, uint32_t length)
{
    for (uint32_t i = 0; i < length; ++i)
        if (field[i] != 0u) return false;
    return true;
}

/* Strict octal: at least one digit, optional one trailing NUL or
 * space, everything else an octal digit. No signs, no inner spaces. */
static bool strict_octal(const uint8_t *field, uint32_t length, uint64_t *value)
{
    if (length == 0u) return false;
    uint32_t end = length;
    uint8_t terminator = field[end - 1u];
    if (terminator == 0u || terminator == (uint8_t)' ') --end;
    if (end == 0u) return false;
    uint64_t result = 0;
    for (uint32_t i = 0; i < end; ++i) {
        uint8_t c = field[i];
        if (c < (uint8_t)'0' || c > (uint8_t)'7') return false;
        uint64_t digit = (uint64_t)(c - (uint8_t)'0');
        if (result > (UINT64_MAX - digit) / 8u) return false;
        result = result * 8u + digit;
    }
    *value = result;
    return true;
}

/* Checksum field: exactly 6 octal digits + NUL + space. */
static bool strict_checksum_field(const uint8_t *field, uint64_t *value)
{
    uint64_t result = 0;
    for (uint32_t i = 0; i < 6u; ++i) {
        uint8_t c = field[i];
        if (c < (uint8_t)'0' || c > (uint8_t)'7') return false;
        result = result * 8u + (uint64_t)(c - (uint8_t)'0');
    }
    if (field[6] != 0u || field[7] != (uint8_t)' ') return false;
    *value = result;
    return true;
}

static uint64_t checksum_compute(const uint8_t *header)
{
    uint64_t sum = 0;
    for (uint32_t i = 0; i < RADISH_INITRD_BLOCK_SIZE; ++i) {
        if (i >= USTAR_OFF_CHKSUM && i < USTAR_OFF_CHKSUM + 8u)
            sum += 0x20u; /* checksum field counted as spaces */
        else
            sum += header[i];
    }
    return sum;
}

/* Name validation: non-empty, NUL-terminated inside the field, no
 * leading '/', no empty/./.. components. Returns the normalized
 * length without a trailing '/' (directories may carry one). */
static bool name_valid(const uint8_t *field, uint32_t field_length,
                       char *out, uint32_t *out_length)
{
    uint32_t length = 0;
    while (length < field_length && field[length] != 0u) ++length;
    if (length == 0u || length >= field_length) return false;
    /* The rest of the name field must be NUL padding. */
    for (uint32_t i = length; i < field_length; ++i)
        if (field[i] != 0u) return false;
    if (field[0] == (uint8_t)'/') return false;
    /* Strip one trailing separator (directory convention). */
    if (length > 1u && field[length - 1u] == (uint8_t)'/') --length;
    if (length == 0u || field[0] == (uint8_t)'/') return false;
    uint32_t component_start = 0;
    for (uint32_t i = 0; i <= length; ++i) {
        if (i != length && field[i] != (uint8_t)'/') continue;
        uint32_t component_length = i - component_start;
        if (component_length == 0u) return false; /* empty or trailing */
        if (component_length == 1u && field[component_start] == (uint8_t)'.')
            return false;
        if (component_length == 2u && field[component_start] == (uint8_t)'.' &&
            field[component_start + 1u] == (uint8_t)'.')
            return false;
        component_start = i + 1u;
    }
    for (uint32_t i = 0; i < length; ++i) out[i] = (char)field[i];
    out[length] = '\0';
    *out_length = length;
    return true;
}

bool initrd_parse(initrd_fs_t *out, const void *data, uint64_t size)
{
    if (out == 0 || data == 0) return false;
    const uint8_t *blob = (const uint8_t *)data;
    /* Minimum: one two-block terminator. Archive length must be a
     * whole number of blocks. */
    if (size < RADISH_INITRD_BLOCK_SIZE * 2u) return false;
    if ((size % RADISH_INITRD_BLOCK_SIZE) != 0u) return false;

    out->blob = blob;
    out->blob_size = size;
    out->count = 0;

    /* Terminator: the first all-zero block starts a tail that is
     * entirely zero and at least two blocks long (record padding
     * after the terminator is allowed and must be zero). */
    uint64_t block_count = size / RADISH_INITRD_BLOCK_SIZE;
    uint64_t first_zero = block_count;
    for (uint64_t block = 0; block < block_count; ++block) {
        if (block_is_zero(blob + block * RADISH_INITRD_BLOCK_SIZE)) {
            first_zero = block;
            break;
        }
    }
    if (first_zero == block_count) return false;            /* no terminator */
    if (first_zero + 2u > block_count) return false;        /* one block only */
    for (uint64_t block = first_zero; block < block_count; ++block)
        if (!block_is_zero(blob + block * RADISH_INITRD_BLOCK_SIZE))
            return false; /* garbage after a zero gap */
    uint64_t data_end = first_zero * RADISH_INITRD_BLOCK_SIZE;

    uint64_t position = 0;
    while (position < data_end) {
        if (out->count >= RADISH_INITRD_MAX_ENTRIES) return false;
        /* A zero block before the terminator is an invalid gap. */
        if (block_is_zero(blob + position)) return false;

        const uint8_t *header = blob + position;
        uint64_t stored_checksum = 0;
        if (!strict_checksum_field(header + USTAR_OFF_CHKSUM, &stored_checksum))
            return false;
        if (checksum_compute(header) != stored_checksum) return false;
        /* POSIX uSTAR magic/version only. */
        if (header[USTAR_OFF_MAGIC] != 'u' || header[USTAR_OFF_MAGIC + 1u] != 's' ||
            header[USTAR_OFF_MAGIC + 2u] != 't' ||
            header[USTAR_OFF_MAGIC + 3u] != 'a' ||
            header[USTAR_OFF_MAGIC + 4u] != 'r' ||
            header[USTAR_OFF_MAGIC + 5u] != 0u)
            return false;
        if (header[USTAR_OFF_VERSION] != '0' || header[USTAR_OFF_VERSION + 1u] != '0')
            return false;

        uint8_t type = header[USTAR_OFF_TYPEFLAG];
        if (type != USTAR_TYPE_REGULAR && type != USTAR_TYPE_REGULAR_ALT &&
            type != USTAR_TYPE_DIRECTORY)
            return false;

        /* Fields the bootstrap subset never uses must be empty. */
        if (!field_all_zero(header + USTAR_OFF_LINKNAME, 100u)) return false;
        if (!field_all_zero(header + USTAR_OFF_PREFIX, 155u)) return false;
        if (!field_all_zero(header + USTAR_OFF_UNAME, 32u)) return false;
        if (!field_all_zero(header + USTAR_OFF_GNAME, 32u)) return false;
        if (!field_all_zero(header + USTAR_OFF_DEVMAJOR, 8u)) return false;
        if (!field_all_zero(header + USTAR_OFF_DEVMINOR, 8u)) return false;

        uint64_t mode = 0, uid = 0, gid = 0, file_size = 0, mtime = 0;
        if (!strict_octal(header + USTAR_OFF_MODE, 8u, &mode)) return false;
        if (!strict_octal(header + USTAR_OFF_UID, 8u, &uid)) return false;
        if (!strict_octal(header + USTAR_OFF_GID, 8u, &gid)) return false;
        if (!strict_octal(header + USTAR_OFF_SIZE, 12u, &file_size)) return false;
        if (!strict_octal(header + USTAR_OFF_MTIME, 12u, &mtime)) return false;
        (void)mode; (void)uid; (void)gid; (void)mtime;
        if (type == USTAR_TYPE_DIRECTORY && file_size != 0u) return false;

        char name[RADISH_INITRD_NAME_MAX + 1u];
        uint32_t name_length = 0;
        if (!name_valid(header + USTAR_OFF_NAME, RADISH_INITRD_NAME_MAX, name,
                        &name_length))
            return false;
        (void)name_length;

        /* Bounds: data region must fit before the terminator with
         * block padding, with overflow checks on every step. */
        uint64_t data_offset = position + RADISH_INITRD_BLOCK_SIZE;
        uint64_t padded = (file_size + RADISH_INITRD_BLOCK_SIZE - 1u) &
                          ~(uint64_t)(RADISH_INITRD_BLOCK_SIZE - 1u);
        if (padded < file_size) return false; /* overflow in rounding */
        if (data_offset > data_end || padded > data_end - data_offset)
            return false;

        /* Duplicate names are ambiguous and rejected. */
        for (uint32_t i = 0; i < out->count; ++i)
            if (ustar_strcmp(out->entries[i].name, name) == 0) return false;

        initrd_entry_t *entry = &out->entries[out->count];
        for (uint32_t i = 0; i <= name_length; ++i) entry->name[i] = name[i];
        entry->data_offset = data_offset;
        entry->size = file_size;
        entry->type = type;
        ++out->count;

        position = data_offset + padded;
        if (position < data_offset) return false; /* overflow */
    }
    /* Every data block must be consumed exactly. */
    if (position != data_end) return false;
    return true;
}

const initrd_entry_t *initrd_lookup_regular(const initrd_fs_t *fs,
                                            const char *path)
{
    if (fs == 0 || path == 0 || path[0] == '\0') return 0;
    for (uint32_t i = 0; i < fs->count; ++i) {
        const initrd_entry_t *entry = &fs->entries[i];
        if (entry->type != USTAR_TYPE_REGULAR) continue;
        if (ustar_strcmp(entry->name, path) == 0) return entry;
    }
    return 0;
}

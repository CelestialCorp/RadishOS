/* Host integration test for the strict uSTAR initrd parser (ADR 0009).
 *
 * Runs on the build host: validates the deterministic archive that
 * make initrd produced (round-trip against the real init ELF), then
 * exercises every corruption class the kernel must reject. Shares the
 * exact parser object the kernel links (kernel/initrd/ustar.c).
 *
 * Usage: test-initrd-fs [build/initrd.tar]
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ustar.h"

static int failures = 0;

#define CHECK(cond, name)                                                      \
    do {                                                                       \
        if (!(cond)) {                                                         \
            fprintf(stderr, "test-initrd-fs: FAIL %s\n", name);                \
            ++failures;                                                        \
        }                                                                      \
    } while (0)

/* --- minimal uSTAR builder (mirrors the kernel test) --- */

static void put_bytes(unsigned char *header, unsigned offset, const char *text,
                      unsigned field_length)
{
    unsigned i = 0;
    while (text[i] != '\0' && i < field_length) {
        header[offset + i] = (unsigned char)text[i];
        ++i;
    }
}

static void put_octal(unsigned char *header, unsigned offset,
                      unsigned field_length, unsigned long long value)
{
    for (unsigned i = 0; i < field_length; ++i) header[offset + i] = '0';
    header[offset + field_length - 1u] = '\0';
    unsigned position = field_length - 1u;
    while (value != 0u && position > 0u) {
        --position;
        header[offset + position] = (unsigned char)('0' + (value & 7u));
        value >>= 3;
    }
}

static void finish_header(unsigned char *header)
{
    unsigned long long sum = 0;
    for (unsigned i = 0; i < RADISH_INITRD_BLOCK_SIZE; ++i) {
        if (i >= USTAR_OFF_CHKSUM && i < USTAR_OFF_CHKSUM + 8u)
            sum += 0x20u;
        else
            sum += header[i];
    }
    for (unsigned i = 0; i < 6u; ++i) {
        header[USTAR_OFF_CHKSUM + 5u - i] =
            (unsigned char)('0' + (sum & 7u));
        sum >>= 3;
    }
    header[USTAR_OFF_CHKSUM + 6u] = '\0';
    header[USTAR_OFF_CHKSUM + 7u] = ' ';
}

static size_t write_entry(unsigned char *buffer, const char *name,
                          unsigned char type, const unsigned char *payload,
                          unsigned long long size)
{
    unsigned char *header = buffer;
    memset(header, 0, RADISH_INITRD_BLOCK_SIZE);
    put_bytes(header, USTAR_OFF_NAME, name, RADISH_INITRD_NAME_MAX);
    put_octal(header, USTAR_OFF_MODE, 8u, 0644u);
    put_octal(header, USTAR_OFF_UID, 8u, 0u);
    put_octal(header, USTAR_OFF_GID, 8u, 0u);
    put_octal(header, USTAR_OFF_SIZE, 12u, size);
    put_octal(header, USTAR_OFF_MTIME, 12u, 0u);
    header[USTAR_OFF_TYPEFLAG] = type;
    put_bytes(header, USTAR_OFF_MAGIC, "ustar", 6u);
    header[USTAR_OFF_MAGIC + 5u] = '\0';
    header[USTAR_OFF_VERSION] = '0';
    header[USTAR_OFF_VERSION + 1u] = '0';
    finish_header(header);
    size_t written = RADISH_INITRD_BLOCK_SIZE;
    if (type == USTAR_TYPE_REGULAR || type == USTAR_TYPE_REGULAR_ALT) {
        if (payload != NULL && size > 0)
            memcpy(buffer + written, payload, (size_t)size);
        unsigned long long padded =
            (size + RADISH_INITRD_BLOCK_SIZE - 1u) &
            ~(unsigned long long)(RADISH_INITRD_BLOCK_SIZE - 1u);
        memset(buffer + written + size, 0, (size_t)(padded - size));
        written += (size_t)padded;
    }
    return written;
}

static size_t write_terminator(unsigned char *buffer)
{
    memset(buffer, 0, RADISH_INITRD_BLOCK_SIZE * 2u);
    return RADISH_INITRD_BLOCK_SIZE * 2u;
}

static const unsigned char payload_text[] = "radish-init-elf-payload";

static size_t build_valid(unsigned char *buffer, int with_directory)
{
    size_t offset = 0;
    if (with_directory)
        offset += write_entry(buffer + offset, "boot", USTAR_TYPE_DIRECTORY,
                              NULL, 0);
    offset += write_entry(buffer + offset, "boot/init", USTAR_TYPE_REGULAR,
                          payload_text, sizeof(payload_text) - 1u);
    offset += write_terminator(buffer + offset);
    return offset;
}

static void expect_reject(const unsigned char *buffer, size_t size,
                          const char *name)
{
    initrd_fs_t fs;
    CHECK(!initrd_parse(&fs, buffer, size), name);
}

static void test_hand_built_round_trip(void)
{
    static unsigned char archive[RADISH_INITRD_BLOCK_SIZE * 16u];
    /* Large enough for the65-entry overflow case (65*1024 + 1024). */
    static unsigned char scratch[RADISH_INITRD_BLOCK_SIZE * 140u];
    size_t size = build_valid(archive, 1);

    initrd_fs_t fs;
    CHECK(initrd_parse(&fs, archive, size), "valid parse");
    CHECK(fs.count == 2u, "entry count");
    const initrd_entry_t *entry =
        initrd_lookup_regular(&fs, "boot/init");
    CHECK(entry != NULL, "lookup boot/init");
    if (entry != NULL) {
        CHECK(entry->size == sizeof(payload_text) - 1u, "entry size");
        CHECK(memcmp(archive + entry->data_offset, payload_text,
                     sizeof(payload_text) - 1u) == 0,
              "entry bytes");
    }
    CHECK(initrd_lookup_regular(&fs, "boot") == NULL, "dir not regular");
    CHECK(initrd_lookup_regular(&fs, "missing") == NULL, "missing path");

    /* Corruption classes. */
    CHECK(!initrd_parse(&fs, archive, RADISH_INITRD_BLOCK_SIZE),
          "short archive");
    CHECK(!initrd_parse(&fs, archive, size - 1u), "unaligned size");

    memcpy(scratch, archive, size);
    scratch[USTAR_OFF_MAGIC] = 'X';
    expect_reject(scratch, size, "bad magic");

    memcpy(scratch, archive, size);
    scratch[USTAR_OFF_VERSION + 1u] = '9';
    expect_reject(scratch, size, "bad version");

    memcpy(scratch, archive, size);
    scratch[USTAR_OFF_NAME] = (unsigned char)('b' + 1);
    expect_reject(scratch, size, "checksum mismatch");

    memcpy(scratch, archive, size);
    scratch[USTAR_OFF_SIZE + 3u] = 'x';
    expect_reject(scratch, size, "malformed octal size");

    memcpy(scratch, archive, size);
    put_octal(scratch + RADISH_INITRD_BLOCK_SIZE, USTAR_OFF_SIZE, 12u,
              0x100000u);
    finish_header(scratch + RADISH_INITRD_BLOCK_SIZE);
    expect_reject(scratch, size, "size out of range");

    memcpy(scratch, archive, size);
    scratch[0] = '/';
    finish_header(scratch);
    expect_reject(scratch, size, "absolute path");

    memcpy(scratch, archive, size);
    scratch[0] = 'x';
    scratch[1] = '/';
    scratch[2] = '.';
    scratch[3] = '.';
    scratch[4] = '/';
    scratch[5] = 'i';
    scratch[6] = 'n';
    scratch[7] = 'i';
    scratch[8] = 't';
    finish_header(scratch);
    expect_reject(scratch, size, "path traversal");

    memcpy(scratch, archive, size);
    scratch[USTAR_OFF_TYPEFLAG] = '2';
    finish_header(scratch);
    expect_reject(scratch, size, "symlink rejected");

    memcpy(scratch, archive, size);
    scratch[USTAR_OFF_TYPEFLAG] = 'x';
    finish_header(scratch);
    expect_reject(scratch, size, "pax extension rejected");

    memcpy(scratch, archive, size);
    scratch[USTAR_OFF_LINKNAME] = 't';
    finish_header(scratch);
    expect_reject(scratch, size, "linkname rejected");

    memcpy(scratch, archive, size);
    scratch[size - 1u] = 1u;
    expect_reject(scratch, size, "missing terminator");

    /* Duplicate names. */
    size_t offset =
        write_entry(scratch, "boot/init", USTAR_TYPE_REGULAR, payload_text,
                    sizeof(payload_text) - 1u);
    offset += write_entry(scratch + offset, "boot/init", USTAR_TYPE_REGULAR,
                          payload_text, sizeof(payload_text) - 1u);
    offset += write_terminator(scratch + offset);
    expect_reject(scratch, offset, "duplicate names");

    /* Excessive entry count (>64). */
    offset = 0;
    char name[32];
    for (unsigned i = 0; i < 65u; ++i) {
        snprintf(name, sizeof(name), "f%03u", i);
        offset += write_entry(scratch + offset, name, USTAR_TYPE_REGULAR,
                              payload_text, sizeof(payload_text) - 1u);
    }
    offset += write_terminator(scratch + offset);
    expect_reject(scratch, offset, "too many entries");
}

static void test_real_initrd(const char *path)
{
    FILE *handle = fopen(path, "rb");
    if (handle == NULL) {
        fprintf(stderr, "test-initrd-fs: cannot open %s\n", path);
        ++failures;
        return;
    }
    fseek(handle, 0, SEEK_END);
    long length = ftell(handle);
    fseek(handle, 0, SEEK_SET);
    if (length <= 0) {
        fclose(handle);
        fprintf(stderr, "test-initrd-fs: empty %s\n", path);
        ++failures;
        return;
    }
    unsigned char *blob = (unsigned char *)malloc((size_t)length);
    if (blob == NULL || fread(blob, 1u, (size_t)length, handle) !=
                            (size_t)length) {
        fclose(handle);
        free(blob);
        fprintf(stderr, "test-initrd-fs: read failed %s\n", path);
        ++failures;
        return;
    }
    fclose(handle);

    initrd_fs_t fs;
    CHECK(initrd_parse(&fs, blob, (uint64_t)length), "real archive parses");
    const initrd_entry_t *init = initrd_lookup_regular(&fs, "boot/init");
    CHECK(init != NULL, "real archive has boot/init");
    if (init != NULL) {
        CHECK(init->size > 0u, "init image non-empty");
        /* ELF magic of the embedded init program. */
        CHECK(init->size >= 4u &&
                  memcmp(blob + init->data_offset, "\177ELF", 4u) == 0,
              "init image is ELF");
    }
    free(blob);
}

int main(int argc, char **argv)
{
    test_hand_built_round_trip();
    if (argc > 1) test_real_initrd(argv[1]);
    if (failures != 0) {
        fprintf(stderr, "test-initrd-fs: %d failure(s)\n", failures);
        return 1;
    }
    printf("test-initrd-fs: PASS\n");
    return 0;
}

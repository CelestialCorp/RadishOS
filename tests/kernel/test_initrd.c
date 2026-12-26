#include <stdbool.h>
#include <stdint.h>

#include "debug/format.h"
#include "debug/log.h"
#include "debug/serial.h"
#include "initrd/initrd.h"
#include "initrd/ustar.h"
#include "test.h"
#include <shared/protocol.h>

void kernel_process_lifecycle_test_run(void);

/* M5e acceptance: the strict parser rejects every corruption class
 * (ADR 0009) and the first init process boots from the validated
 * Limine module in Ring 3. */

/* --- minimal in-memory uSTAR builder (test-only) --- */

static void put_bytes(uint8_t *header, uint32_t offset, const char *text,
                      uint32_t field_length)
{
    uint32_t i = 0;
    while (text[i] != '\0' && i < field_length) {
        header[offset + i] = (uint8_t)text[i];
        ++i;
    }
}

static void put_octal(uint8_t *header, uint32_t offset, uint32_t field_length,
                      uint64_t value)
{
    /* Right-justified octal, NUL-terminated, zero-padded. */
    for (uint32_t i = 0; i < field_length; ++i) header[offset + i] = (uint8_t)'0';
    header[offset + field_length - 1u] = 0u;
    uint32_t position = field_length - 1u;
    while (value != 0u && position > 0u) {
        --position;
        header[offset + position] = (uint8_t)('0' + (value & 7u));
        value >>= 3;
    }
}

static void finish_header(uint8_t *header)
{
    uint64_t sum = 0;
    for (uint32_t i = 0; i < RADISH_INITRD_BLOCK_SIZE; ++i) {
        if (i >= USTAR_OFF_CHKSUM && i < USTAR_OFF_CHKSUM + 8u)
            sum += 0x20u;
        else
            sum += header[i];
    }
    /*6 octal digits + NUL + space. */
    for (uint32_t i = 0; i < 6u; ++i) header[USTAR_OFF_CHKSUM + 5u - i] =
        (uint8_t)('0' + (sum & 7u)), sum >>= 3;
    header[USTAR_OFF_CHKSUM + 6u] = 0u;
    header[USTAR_OFF_CHKSUM + 7u] = (uint8_t)' ';
}

/* Writes one entry header (and payload when size>0); returns the
 * total bytes written (header + padded payload). */
static uint64_t write_entry(uint8_t *buffer, const char *name, uint8_t type,
                            const uint8_t *payload, uint64_t size)
{
    uint8_t *header = buffer;
    for (uint32_t i = 0; i < RADISH_INITRD_BLOCK_SIZE; ++i) header[i] = 0;
    put_bytes(header, USTAR_OFF_NAME, name, RADISH_INITRD_NAME_MAX);
    put_octal(header, USTAR_OFF_MODE, 8u, 0644u);
    put_octal(header, USTAR_OFF_UID, 8u, 0u);
    put_octal(header, USTAR_OFF_GID, 8u, 0u);
    put_octal(header, USTAR_OFF_SIZE, 12u, size);
    put_octal(header, USTAR_OFF_MTIME, 12u, 0u);
    header[USTAR_OFF_TYPEFLAG] = type;
    put_bytes(header, USTAR_OFF_MAGIC, "ustar", 6u);
    header[USTAR_OFF_MAGIC + 5u] = 0u;
    header[USTAR_OFF_VERSION] = (uint8_t)'0';
    header[USTAR_OFF_VERSION + 1u] = (uint8_t)'0';
    finish_header(header);
    uint64_t written = RADISH_INITRD_BLOCK_SIZE;
    if (type == USTAR_TYPE_REGULAR || type == USTAR_TYPE_REGULAR_ALT) {
        for (uint64_t i = 0; i < size; ++i)
            buffer[written + i] = payload[i];
        uint64_t padded = (size + RADISH_INITRD_BLOCK_SIZE - 1u) &
                          ~(uint64_t)(RADISH_INITRD_BLOCK_SIZE - 1u);
        for (uint64_t i = size; i < padded; ++i) buffer[written + i] = 0;
        written += padded;
    }
    return written;
}

static uint64_t write_terminator(uint8_t *buffer)
{
    for (uint32_t i = 0; i < RADISH_INITRD_BLOCK_SIZE * 2u; ++i) buffer[i] = 0;
    return RADISH_INITRD_BLOCK_SIZE * 2u;
}

static const uint8_t payload_text[] = "radish-init-elf-payload";

static uint64_t build_valid(uint8_t *buffer, bool with_directory)
{
    uint64_t offset = 0;
    if (with_directory)
        offset += write_entry(buffer + offset, "boot", USTAR_TYPE_DIRECTORY, 0, 0);
    offset += write_entry(buffer + offset, "boot/init", USTAR_TYPE_REGULAR,
                          payload_text, sizeof(payload_text) - 1u);
    offset += write_terminator(buffer + offset);
    return offset;
}

static void expect_parse(const uint8_t *buffer, uint64_t size, bool must_pass,
                         uint32_t fail_code)
{
    initrd_fs_t fs;
    if (initrd_parse(&fs, buffer, size) != must_pass) kernel_test_fail(fail_code);
}

static void test_parser_units(void)
{
    static uint8_t archive[RADISH_INITRD_BLOCK_SIZE * 16u];
    static uint8_t scratch[RADISH_INITRD_BLOCK_SIZE * 16u];
    uint64_t size = build_valid(archive, true);

    initrd_fs_t fs;
    if (!initrd_parse(&fs, archive, size)) kernel_test_fail(0xd3u);
    if (fs.count != 2u) kernel_test_fail(0xd4u);
    const initrd_entry_t *init_entry =
        initrd_lookup_regular(&fs, RADISH_BOOT_INIT_ARCHIVE_NAME);
    if (init_entry == 0 || init_entry->size != sizeof(payload_text) - 1u)
        kernel_test_fail(0xd5u);
    for (uint64_t i = 0; i < init_entry->size; ++i)
        if (archive[init_entry->data_offset + i] != payload_text[i])
            kernel_test_fail(0xd6u);
    /* Directories never match a regular lookup; unknown paths fail. */
    if (initrd_lookup_regular(&fs, "boot") != 0) kernel_test_fail(0xd7u);
    if (initrd_lookup_regular(&fs, "boot/other") != 0) kernel_test_fail(0xd8u);

    /* Short and unaligned archives. */
    expect_parse(archive, RADISH_INITRD_BLOCK_SIZE, false, 0xd9u);
    expect_parse(archive, size - 1u, false, 0xdau);

    /* Bad magic. */
    for (uint64_t i = 0; i < size; ++i) scratch[i] = archive[i];
    scratch[USTAR_OFF_MAGIC] = 'X';
    expect_parse(scratch, size, false, 0xdbu);
    for (uint64_t i = 0; i < size; ++i) scratch[i] = archive[i];
    scratch[USTAR_OFF_VERSION + 1u] = '9';
    expect_parse(scratch, size, false, 0xdcu);

    /* Checksum mismatch (header byte flipped, checksum untouched). */
    for (uint64_t i = 0; i < size; ++i) scratch[i] = archive[i];
    scratch[USTAR_OFF_NAME] = 'b' + 1u; /* 'c'oot/init */
    expect_parse(scratch, size, false, 0xddu);

    /* Malformed size octal. */
    for (uint64_t i = 0; i < size; ++i) scratch[i] = archive[i];
    scratch[USTAR_OFF_SIZE + 3u] = (uint8_t)'x';
    expect_parse(scratch, size, false, 0xdeu);

    /* Out-of-range size on the file header: claims far more data
     * than the archive holds (checksum recomputed so the bounds check
     * itself is exercised). */
    for (uint64_t i = 0; i < size; ++i) scratch[i] = archive[i];
    put_octal(scratch + RADISH_INITRD_BLOCK_SIZE, USTAR_OFF_SIZE, 12u,
              0x100000u);
    finish_header(scratch + RADISH_INITRD_BLOCK_SIZE);
    expect_parse(scratch, size, false, 0xdfu);

    /* Path violations. */
    for (uint64_t i = 0; i < size; ++i) scratch[i] = archive[i];
    scratch[0] = '/';
    finish_header(scratch);
    expect_parse(scratch, size, false, 0xe0u);
    for (uint64_t i = 0; i < size; ++i) scratch[i] = archive[i];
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
    expect_parse(scratch, size, false, 0xe1u);

    /* Unsupported types: symlink and pax extension. */
    for (uint64_t i = 0; i < size; ++i) scratch[i] = archive[i];
    scratch[USTAR_OFF_TYPEFLAG] = '2';
    finish_header(scratch);
    expect_parse(scratch, size, false, 0xe2u);
    for (uint64_t i = 0; i < size; ++i) scratch[i] = archive[i];
    scratch[USTAR_OFF_TYPEFLAG] = 'x';
    finish_header(scratch);
    expect_parse(scratch, size, false, 0xe3u);

    /* Non-empty linkname (hard/symbolic link target). */
    for (uint64_t i = 0; i < size; ++i) scratch[i] = archive[i];
    scratch[USTAR_OFF_LINKNAME] = 't';
    finish_header(scratch);
    expect_parse(scratch, size, false, 0xe4u);

    /* Missing terminator: last1024 bytes must be zero blocks. */
    for (uint64_t i = 0; i < size; ++i) scratch[i] = archive[i];
    scratch[size - 1u] = 1u;
    expect_parse(scratch, size, false, 0xe5u);

    /* Duplicate names. */
    for (uint64_t i = 0; i < size; ++i) scratch[i] = archive[i];
    /* Rebuild: directory named boot/init twice. */
    uint64_t offset = write_entry(scratch, "boot/init", USTAR_TYPE_REGULAR,
                                  payload_text, sizeof(payload_text) - 1u);
    offset += write_entry(scratch + offset, "boot/init", USTAR_TYPE_REGULAR,
                          payload_text, sizeof(payload_text) - 1u);
    offset += write_terminator(scratch + offset);
    expect_parse(scratch, offset, false, 0xe6u);

    log_info("M5 initrd parser rejection units passed");
    serial_write("RADISHOS:M5:INITRD_PARSE:PASS\n");
}

static void test_module_and_init(void)
{
    if (!initrd_init()) kernel_test_fail(0xe7u);
    uint64_t image_size = 0;
    const uint8_t *image =
        initrd_lookup_file(RADISH_BOOT_INIT_ARCHIVE_NAME, &image_size);
    if (image == 0 || image_size == 0u) kernel_test_fail(0xe8u);
    serial_write("RADISHOS:M5:INITRD:PASS\n");

    kernel_process_lifecycle_test_run();

    if (!initrd_boot_first_init()) kernel_test_fail(0xe9u);
    log_info("M5 first init process passed");
    serial_write("RADISHOS:M5:INIT:PASS\n");

    if (!initrd_boot_vfs_init()) kernel_test_fail(0xeau);
    log_info("M6 VFS process bootstrap passed");
    serial_write("RADISHOS:M6:VFS:PASS\n");
}

void kernel_initrd_test_run(void)
{
    log_info("M5 initrd tests begin");
    test_parser_units();
    test_module_and_init();
    log_info("M5 initrd tests passed");
}

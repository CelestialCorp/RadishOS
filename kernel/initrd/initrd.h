#ifndef RADISHOS_KERNEL_INITRD_INITRD_H
#define RADISHOS_KERNEL_INITRD_INITRD_H

#include <stdbool.h>
#include <stdint.h>

#include "ustar.h"

/* Kernel-side initrd bootstrap (M5e): capture the Limine module,
 * validate it before any read, and expose a read-only file view.
 * The module pointer comes from the bootloader; it is sanity-checked
 * against size/alignment bounds and then fully validated by the
 * strict parser before any entry is trusted. */

#define RADISH_INITRD_MAX_SIZE (64ull * 1024ull * 1024ull)

/* Capture and validate the first Limine module as the initrd.
 * Fails when the module is absent, malformed, or fails parsing. */
bool initrd_init(void);

/* True when a valid initrd view is available. */
bool initrd_is_ready(void);

/* Look up an exact regular-file path inside the validated archive;
 * returns a pointer into the module blob plus its logical size. */
const uint8_t *initrd_lookup_file(const char *path, uint64_t *size);

/* Load and start the first init process (RADISH_BOOT_INIT_ARCHIVE_NAME)
 * from the validated archive with a fresh 64 KiB user stack. M5f may
 * grant only the bootstrap device QUERY capability before scheduling.
 * Blocks until init exits and returns true only when it exits with
 * RADISH_INIT_EXIT_SUCCESS. */
bool initrd_boot_first_init(void);

/* Load and start the devmgr service (boot/devmgr) from the validated
 * archive. devmgr is a long-running server: the function starts it and
 * returns immediately without waiting for exit. */
bool initrd_boot_devmgr_init(void);

/* Load and start the VFS service (boot/vfs) from the validated archive.
 * VFS is a long-running server and is started without waiting for exit. */
bool initrd_boot_vfs_init(void);

/* Load and start the Supervisor (boot/supervisor) from the validated
 * archive. The Supervisor is a long-running server: the function starts
 * it and returns immediately without waiting for exit. */
bool initrd_boot_supervisor_init(void);

#endif /* RADISHOS_KERNEL_INITRD_INITRD_H */

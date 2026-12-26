#ifndef RADISHOS_SHARED_PROTOCOL_H
#define RADISHOS_SHARED_PROTOCOL_H

/* Bootstrap protocol constants shared between the kernel, the initrd
 * generator and the init process (M5e). This is not a filesystem or
 * a general loader API — it only fixes the bootstrap contract. */

#include <abi/types.h>

/* Exact path of the init program inside the uSTAR initrd. The archive
 * stores relative names (no leading '/'); the kernel strips it. */
#define RADISH_BOOT_INIT_PATH "/boot/init"
#define RADISH_BOOT_INIT_ARCHIVE_NAME "boot/init"

/* Initrd module label requested from the bootloader. */
#define RADISH_BOOT_INITRD_LABEL "radishos-initrd"

/* Single bootstrap device capability granted to init: the VirtIO
 * block disk of the QEMU bootstrap path (ADR 0006). */
#define RADISH_DEVICE_NONE 0u
#define RADISH_DEVICE_VIRTIO_BLOCK 1u
#define RADISH_DEVICE_PCI_BRIDGE 2u
#define RADISH_DEVICE_ATA 3u

/* init exits with this code on successful bootstrap. */
#define RADISH_INIT_EXIT_SUCCESS 0u
#define RADISH_INIT_EXIT_FAILURE 1u

/* Bootstrap capability handles: grants installed before a process
 * starts occupy handle slots from index1 upward with generation1,
 * so the Nth grant has handle value (1 << 8) | N. */
#define RADISH_BOOT_HANDLE_FIRST 0x101u
#define RADISH_BOOT_HANDLE(n) ((0x100u) | (radish_u32)(n))

#endif /* RADISHOS_SHARED_PROTOCOL_H */

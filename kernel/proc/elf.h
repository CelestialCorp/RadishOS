#ifndef RADISHOS_KERNEL_PROC_ELF_H
#define RADISHOS_KERNEL_PROC_ELF_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "process.h"

/* M5 ELF64 loader (strict subset, ADR 0011): validates a static
 * x86-64 executable image and maps its PT_LOAD segments into the
 * process address space with segment permissions. Malformed images
 * are rejected before any mapping is created (bounds, alignment,
 * byte/page overlap, user-half containment, entry inside an executable
 * segment). Returns the entry point through `entry_out`. */
bool process_load_elf(process_t *process, const void *image, size_t size,
                      uint64_t *entry_out);

#endif /* RADISHOS_KERNEL_PROC_ELF_H */

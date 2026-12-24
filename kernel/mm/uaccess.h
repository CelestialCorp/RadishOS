#ifndef RADISHOS_KERNEL_MM_UACCESS_H
#define RADISHOS_KERNEL_MM_UACCESS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* M5 uaccess: the only sanctioned way for the kernel to touch user
 * memory. Every copy validates the whole range first (non-null,
 * non-wrapping, canonical, inside the user half) and then walks the
 * page tables of the current address space requiring present+user
 * (+write for outputs) on every page. Copies run with interrupts
 * masked so a validated mapping cannot disappear underneath them on
 * the single bootstrap CPU. */

bool uaccess_range_ok(const void *user_pointer, size_t length);
/* Probe: range arithmetic + page-table walk without copying. */
bool uaccess_input_ok(const void *user_pointer, size_t length);
bool uaccess_output_ok(void *user_pointer, size_t length);
bool copy_from_user(void *destination, const void *user_source, size_t length);
bool copy_to_user(void *user_destination, const void *source, size_t length);

#endif /* RADISHOS_KERNEL_MM_UACCESS_H */

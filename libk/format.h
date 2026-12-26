#ifndef RADISHOS_LIBK_FORMAT_H
#define RADISHOS_LIBK_FORMAT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Format an unsigned value in base 10 or 16, including the NUL terminator. */
bool ku64_to_string(uint64_t value, unsigned int base,
                    char *buffer, size_t capacity);

#endif

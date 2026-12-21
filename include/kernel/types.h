#ifndef RADISHOS_KERNEL_TYPES_H
#define RADISHOS_KERNEL_TYPES_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef uint64_t phys_addr_t;
typedef uint64_t virt_addr_t;
typedef uint64_t size_bytes_t;

#define RADISHOS_ARRAY_COUNT(a) (sizeof(a) / sizeof((a)[0]))
#define RADISHOS_UNUSED(x) ((void)(x))

#endif

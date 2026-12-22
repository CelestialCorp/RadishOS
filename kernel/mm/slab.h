#ifndef RADISHOS_KERNEL_MM_SLAB_H
#define RADISHOS_KERNEL_MM_SLAB_H
#include <stdbool.h>
#include <stddef.h>
bool slab_init(void);
void *slab_alloc(size_t size);
bool slab_free(void *pointer);
#endif

#ifndef RADISHOS_KERNEL_MM_HEAP_H
#define RADISHOS_KERNEL_MM_HEAP_H
#include <stdbool.h>
#include <stddef.h>
bool heap_init(void);
void *heap_alloc(size_t size);
void *heap_calloc(size_t count, size_t size);
bool heap_free(void *pointer);
#endif

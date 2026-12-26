#ifndef RADISHOS_LIBK_MEMORY_H
#define RADISHOS_LIBK_MEMORY_H

#include <stddef.h>
void *kmemcpy(void *destination, const void *source, size_t count);
void *kmemset(void *destination, int value, size_t count);
int kmemcmp(const void *left, const void *right, size_t count);
void *memcpy(void *destination, const void *source, size_t count);
void *memset(void *destination, int value, size_t count);
int memcmp(const void *left, const void *right, size_t count);
void *memmove(void *destination, const void *source, size_t count);

#endif

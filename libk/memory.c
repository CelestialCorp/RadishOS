#include "memory.h"

void *kmemcpy(void *destination, const void *source, size_t count)
{
    unsigned char *out = destination;
    const unsigned char *in = source;
    for (size_t i = 0; i < count; ++i) out[i] = in[i];
    return destination;
}

void *kmemset(void *destination, int value, size_t count)
{
    unsigned char *out = destination;
    for (size_t i = 0; i < count; ++i) out[i] = (unsigned char)value;
    return destination;
}

int kmemcmp(const void *left, const void *right, size_t count)
{
    const unsigned char *a = left;
    const unsigned char *b = right;
    for (size_t i = 0; i < count; ++i) {
        if (a[i] != b[i]) return (int)a[i] - (int)b[i];
    }
    return 0;
}

/* Standard primitive names: the compiler emits calls to these for
 * struct copies and large initializers even with -fno-builtin. */
void *memcpy(void *destination, const void *source, size_t count)
{
    return kmemcpy(destination, source, count);
}

void *memset(void *destination, int value, size_t count)
{
    return kmemset(destination, value, count);
}

int memcmp(const void *left, const void *right, size_t count)
{
    return kmemcmp(left, right, count);
}

void *memmove(void *destination, const void *source, size_t count)
{
    unsigned char *out = destination;
    const unsigned char *in = source;
    if (out == in || count == 0) return destination;
    if (out < in) {
        for (size_t i = 0; i < count; ++i) out[i] = in[i];
    } else {
        for (size_t i = count; i > 0; --i) out[i - 1u] = in[i - 1u];
    }
    return destination;
}

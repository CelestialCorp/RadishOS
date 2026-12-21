#include "format.h"

bool ku64_to_string(uint64_t value, unsigned int base,
                    char *buffer, size_t capacity)
{
    static const char digits[] = "0123456789abcdef";
    char reversed[20];
    size_t count = 0;

    if (buffer == 0 || (base != 10u && base != 16u) || capacity == 0)
        return false;

    do {
        reversed[count++] = digits[value % base];
        value /= base;
    } while (value != 0);

    if (count + 1u > capacity)
        return false;

    for (size_t i = 0; i < count; ++i)
        buffer[i] = reversed[count - i - 1u];
    buffer[count] = '\0';
    return true;
}

#include "radish.h"

size_t strlen(const char *text)
{
    size_t length = 0;
    if (text == 0) return 0;
    while (text[length] != '\0') ++length;
    return length;
}

size_t strnlen(const char *text, size_t limit)
{
    size_t length = 0;
    if (text == 0) return 0;
    while (length < limit && text[length] != '\0') ++length;
    return length;
}

int strcmp(const char *left, const char *right)
{
    while (*left != '\0' && *left == *right) {
        ++left;
        ++right;
    }
    return (int)(unsigned char)*left - (int)(unsigned char)*right;
}

int strncmp(const char *left, const char *right, size_t count)
{
    for (size_t i = 0; i < count; ++i) {
        unsigned char a = (unsigned char)left[i];
        unsigned char b = (unsigned char)right[i];
        if (a != b) return (int)a - (int)b;
        if (a == 0) return 0;
    }
    return 0;
}

char *strcpy(char *destination, const char *source)
{
    size_t i = 0;
    for (;;) {
        destination[i] = source[i];
        if (source[i] == '\0') break;
        ++i;
    }
    return destination;
}

char *strchr(const char *text, int character)
{
    char target = (char)character;
    for (;;) {
        if (*text == target) return (char *)(uintptr_t)text;
        if (*text == '\0') return 0;
        ++text;
    }
}

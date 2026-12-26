#include "string.h"

int kstrcmp(const char *left, const char *right)
{
    while (*left != '\0' && *left == *right) {
        ++left;
        ++right;
    }
    return (unsigned char)*left - (unsigned char)*right;
}

size_t kstrlen(const char *text)
{
    size_t length = 0;
    while (text[length] != '\0') ++length;
    return length;
}

#include <stddef.h>
#include "format.h"

#include "serial.h"

void kprint_u64(uint64_t value)
{
    char buffer[20];
    size_t i = 0;
    if (value == 0) {
        serial_write("0");
        return;
    }
    while (value != 0 && i < sizeof(buffer)) {
        buffer[i++] = (char)('0' + (value % 10));
        value /= 10;
    }
    while (i != 0) {
        char character[2] = { buffer[--i], '\0' };
        serial_write(character);
    }
}

void kprint_hex(uint64_t value)
{
    static const char digits[] = "0123456789abcdef";
    char buffer[16];
    size_t i = 0;
    serial_write("0x");
    do {
        buffer[i++] = digits[value & 0xf];
        value >>= 4;
    } while (value != 0 && i < sizeof(buffer));
    while (i != 0) {
        char character[2] = { buffer[--i], '\0' };
        serial_write(character);
    }
}

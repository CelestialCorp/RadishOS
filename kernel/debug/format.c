#include "format.h"

#include <stddef.h>

#include <format.h>
#include "serial.h"

void kprint_u64(uint64_t value)
{
    char buffer[21];
    if (ku64_to_string(value, 10u, buffer, sizeof(buffer)))
        serial_write(buffer);
    else
        serial_write("<format-error>");
}

void kprint_hex(uint64_t value)
{
    char buffer[17];
    serial_write("0x");
    if (ku64_to_string(value, 16u, buffer, sizeof(buffer)))
        serial_write(buffer);
    else
        serial_write("<format-error>");
}

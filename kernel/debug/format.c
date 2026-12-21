#include "format.h"

#include "serial.h"
#include "libk/format.h"

void kprint_u64(uint64_t value)
{
    char buffer[21];
    if (ku64_to_string(value, 10, buffer, sizeof(buffer)))
        serial_write(buffer);
}

void kprint_hex(uint64_t value)
{
    char buffer[17];
    serial_write("0x");
    if (ku64_to_string(value, 16, buffer, sizeof(buffer)))
        serial_write(buffer);
}

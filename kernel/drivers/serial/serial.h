#ifndef RADISHOS_KERNEL_DRIVERS_SERIAL_H
#define RADISHOS_KERNEL_DRIVERS_SERIAL_H

#include <stdint.h>
#include <stdbool.h>

void serial_init(void);
void serial_write(const char *text);
bool serial_read_ready(void);
bool serial_read(uint8_t *value);

#endif

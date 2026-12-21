#ifndef RADISHOS_KERNEL_DRIVERS_SERIAL_H
#define RADISHOS_KERNEL_DRIVERS_SERIAL_H

#include <stdint.h>

void serial_init(void);
void serial_write(const char *text);

#endif

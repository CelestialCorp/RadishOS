#include "log.h"

#include "serial.h"

void log_write(const char *message) { serial_write(message); }
void log_info(const char *message)
{
    serial_write("[INFO] ");
    serial_write(message);
    serial_write("\n");
}
void log_warn(const char *message)
{
    serial_write("[WARN] ");
    serial_write(message);
    serial_write("\n");
}
void log_error(const char *message)
{
    serial_write("[ERROR] ");
    serial_write(message);
    serial_write(": ");
}

#include "serial.h"

#define COM1 0x3F8u
#define SERIAL_TX_POLL_LIMIT 1000000u

static inline void outb(uint16_t port, uint8_t value)
{
    __asm__ volatile ("outb %0, %1" : : "a"(value), "Nd"(port));
}

static inline uint8_t inb(uint16_t port)
{
    uint8_t value;
    __asm__ volatile ("inb %1, %0" : "=a"(value) : "Nd"(port));
    return value;
}

void serial_init(void)
{
    outb(COM1 + 1, 0x00);
    outb(COM1 + 3, 0x80);
    outb(COM1 + 0, 0x01);
    outb(COM1 + 1, 0x00);
    outb(COM1 + 3, 0x03);
    outb(COM1 + 2, 0xC7);
    outb(COM1 + 4, 0x0B);
}

static void serial_putc(char value)
{
    for (unsigned int attempt = 0; attempt < SERIAL_TX_POLL_LIMIT; ++attempt) {
        if ((inb(COM1 + 5) & 0x20) != 0) {
            outb(COM1, (uint8_t)value);
            return;
        }
        __asm__ volatile ("pause");
    }
    /* Early diagnostic output is best-effort; never deadlock on a missing UART. */
}

void serial_write(const char *text)
{
    if (text == 0)
        return;

    while (*text != '\0') {
        if (*text == '\n')
            serial_putc('\r');
        serial_putc(*text++);
    }
}

bool serial_read_ready(void)
{
    return (inb(COM1 + 5) & 0x01u) != 0u;
}

bool serial_read(uint8_t *value)
{
    if (value == 0 || !serial_read_ready()) return false;
    *value = inb(COM1);
    return true;
}

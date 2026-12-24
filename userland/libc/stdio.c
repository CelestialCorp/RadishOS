#include "radish.h"

/* Console output is the kernel log in M5 (ADR 0011): there is no
 * separate console device. Lines are buffered until '\n' or flush. */

#define STDIO_LINE_MAX 240u

static char line_buffer[STDIO_LINE_MAX];
static size_t line_length;

static void flush_line(void)
{
    if (line_length == 0) return;
    (void)radish_log(RADISH_LOG_INFO, line_buffer, line_length);
    line_length = 0;
}

int putchar(int character)
{
    if (line_length + 1u >= STDIO_LINE_MAX) flush_line();
    if (character == '\n') {
        line_buffer[line_length++] = (char)character;
        flush_line();
        return character;
    }
    line_buffer[line_length++] = (char)character;
    return character;
}

int puts(const char *text)
{
    if (text == 0) return -1;
    for (const char *c = text; *c != '\0'; ++c) (void)putchar(*c);
    (void)putchar('\n');
    return 0;
}

static void emit_string(const char *text, size_t limit)
{
    for (size_t i = 0; i < limit && text[i] != '\0'; ++i) (void)putchar(text[i]);
}

static void emit_unsigned(uint64_t value, unsigned base, bool uppercase)
{
    char digits[24];
    size_t count = 0;
    const char *alphabet = uppercase ? "0123456789ABCDEF" : "0123456789abcdef";
    if (value == 0) digits[count++] = '0';
    while (value != 0 && count < sizeof(digits)) {
        digits[count++] = alphabet[value % base];
        value /= base;
    }
    while (count > 0) (void)putchar(digits[--count]);
}

static void emit_signed(int64_t value)
{
    if (value < 0) {
        (void)putchar('-');
        emit_unsigned((uint64_t)(-(value + 1)) + 1u, 10, false);
    } else {
        emit_unsigned((uint64_t)value, 10, false);
    }
}

int vprintf(const char *format, va_list arguments)
{
    if (format == 0) return -1;
    for (size_t i = 0; format[i] != '\0'; ++i) {
        if (format[i] != '%') {
            (void)putchar(format[i]);
            continue;
        }
        ++i;
        if (format[i] == '\0') break;
        switch (format[i]) {
        case '%': (void)putchar('%'); break;
        case 'c': (void)putchar(va_arg(arguments, int)); break;
        case 's': {
            const char *text = va_arg(arguments, const char *);
            emit_string(text != 0 ? text : "(null)", SIZE_MAX);
            break;
        }
        case 'd':
        case 'i': emit_signed((int64_t)va_arg(arguments, int)); break;
        case 'u': emit_unsigned((uint64_t)va_arg(arguments, unsigned int), 10, false); break;
        case 'x': emit_unsigned((uint64_t)va_arg(arguments, unsigned int), 16, false); break;
        case 'p':
            (void)putchar('0');
            (void)putchar('x');
            emit_unsigned((uint64_t)(uintptr_t)va_arg(arguments, void *), 16, true);
            break;
        case 'l': {
            ++i;
            if (format[i] == 'l') {
                ++i;
                if (format[i] == 'u' || format[i] == 'd' || format[i] == 'i') {
                    emit_signed((int64_t)va_arg(arguments, long long));
                } else if (format[i] == 'x') {
                    emit_unsigned((uint64_t)va_arg(arguments, unsigned long long), 16,
                                  false);
                }
            } else if (format[i] == 'u') {
                emit_unsigned((uint64_t)va_arg(arguments, unsigned long), 10, false);
            } else if (format[i] == 'x') {
                emit_unsigned((uint64_t)va_arg(arguments, unsigned long), 16, false);
            } else if (format[i] == 'd' || format[i] == 'i') {
                emit_signed((int64_t)va_arg(arguments, long));
            }
            break;
        }
        default: (void)putchar('%'); (void)putchar(format[i]); break;
        }
    }
    return 0;
}

int printf(const char *format, ...)
{
    va_list arguments;
    va_start(arguments, format);
    int result = vprintf(format, arguments);
    va_end(arguments);
    return result;
}

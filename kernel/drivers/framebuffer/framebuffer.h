#ifndef RADISHOS_KERNEL_DRIVERS_FRAMEBUFFER_H
#define RADISHOS_KERNEL_DRIVERS_FRAMEBUFFER_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    bool available;
    volatile void *address;
    uint64_t width;
    uint64_t height;
    uint64_t pitch;
    uint16_t bpp;
} framebuffer_info_t;

bool framebuffer_init(framebuffer_info_t *info);

#endif

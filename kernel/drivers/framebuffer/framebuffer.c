#include "framebuffer.h"

#include "boot/limine_requests.h"

bool framebuffer_init(framebuffer_info_t *info)
{
    if (info == 0)
        return false;

    *info = (framebuffer_info_t){0};

    struct limine_framebuffer_response *response =
        limine_framebuffer_request.response;
    if (response == 0 || response->framebuffer_count == 0 ||
        response->framebuffers == 0 || response->framebuffers[0] == 0)
        return false;

    struct limine_framebuffer *fb = response->framebuffers[0];
    if (fb->address == 0 || fb->width == 0 || fb->height == 0 ||
        fb->pitch == 0 || fb->bpp == 0 || fb->bpp > 64)
        return false;

    if (fb->width > (UINT64_MAX - 7u) / fb->bpp)
        return false;
    uint64_t minimum_pitch = (fb->width * fb->bpp + 7u) / 8u;
    if (fb->pitch < minimum_pitch)
        return false;

    info->available = true;
    info->address = fb->address;
    info->width = fb->width;
    info->height = fb->height;
    info->pitch = fb->pitch;
    info->bpp = fb->bpp;
    return true;
}

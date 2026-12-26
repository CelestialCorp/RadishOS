#ifndef RADISHOS_KERNEL_BOOT_LIMINE_REQUESTS_H
#define RADISHOS_KERNEL_BOOT_LIMINE_REQUESTS_H

#include <stdint.h>

struct limine_bootloader_info_response {
    uint64_t revision;
    char *name;
    char *version;
};
struct limine_bootloader_info_request {
    uint64_t id[4];
    uint64_t revision;
    struct limine_bootloader_info_response *response;
};
struct limine_hhdm_response {
    uint64_t revision;
    uint64_t offset;
};
struct limine_hhdm_request {
    uint64_t id[4];
    uint64_t revision;
    struct limine_hhdm_response *response;
};
struct limine_paging_mode_response {
    uint64_t revision;
    uint64_t mode;
};
struct limine_paging_mode_request {
    uint64_t id[4];
    uint64_t revision;
    struct limine_paging_mode_response *response;
    uint64_t mode;
    uint64_t max_mode;
    uint64_t min_mode;
};
struct limine_memmap_entry {
    uint64_t base;
    uint64_t length;
    uint64_t type;
};
struct limine_memmap_response {
    uint64_t revision;
    uint64_t entry_count;
    struct limine_memmap_entry **entries;
};
struct limine_memmap_request {
    uint64_t id[4];
    uint64_t revision;
    struct limine_memmap_response *response;
};

struct limine_framebuffer {
    void *address;
    uint64_t width, height, pitch;
    uint16_t bpp;
    uint8_t memory_model;
    uint8_t red_mask_size, red_mask_shift;
    uint8_t green_mask_size, green_mask_shift;
    uint8_t blue_mask_size, blue_mask_shift;
    uint8_t unused[7];
    uint64_t edid_size;
    void *edid;
    uint64_t mode_count;
    void *modes;
    uint64_t upright_rotation;
};
struct limine_framebuffer_response {
    uint64_t revision;
    uint64_t framebuffer_count;
    struct limine_framebuffer **framebuffers;
};
struct limine_framebuffer_request {
    uint64_t id[4];
    uint64_t revision;
    struct limine_framebuffer_response *response;
};

struct limine_file {
    uint64_t revision;
    void *address;
    uint64_t size;
    char *path;
    char *cmdline;
    uint32_t media_type;
    uint32_t unused;
    uint32_t tftp_ip;
    uint32_t tftp_port;
};
struct limine_module_response {
    uint64_t revision;
    uint64_t module_count;
    struct limine_file **modules;
};
struct limine_module_request {
    uint64_t id[4];
    uint64_t revision;
    struct limine_module_response *response;
};

/* RSDP (Limine base revision 6). */
struct limine_rsdp_response {
    uint64_t revision;
    void *address;
};
struct limine_rsdp_request {
    uint64_t id[4];
    uint64_t revision;
    struct limine_rsdp_response *response;
};

extern volatile uint64_t limine_base_revision[3];
extern volatile struct limine_bootloader_info_request limine_bootloader_info_request;
extern volatile struct limine_hhdm_request limine_hhdm_request;
extern volatile struct limine_paging_mode_request limine_paging_mode_request;
extern volatile struct limine_memmap_request limine_memmap_request;
extern volatile struct limine_framebuffer_request limine_framebuffer_request;
extern volatile struct limine_module_request limine_module_request;
extern volatile struct limine_rsdp_request limine_rsdp_request;

#endif

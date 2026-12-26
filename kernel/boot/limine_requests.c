#include "limine_requests.h"

#define LIMINE_COMMON_MAGIC_0 0xc7b1dd30df4c8b88
#define LIMINE_COMMON_MAGIC_1 0x0a82e883a194f07b

__attribute__((used, section(".limine_requests_start"), aligned(8)))
static volatile uint64_t requests_start[] = {
    0xf6b8f4b39de7d1ae, 0xfab91a6940fcb9cf,
    0x785c6ed015d3e316, 0x181e920a7852b9d9
};

__attribute__((used, section(".limine_requests"), aligned(8)))
volatile uint64_t limine_base_revision[3] = {
    0xf9562b2d5c95a6c8, 0x6a7b384944536bdc, 6
};

__attribute__((used, section(".limine_requests"), aligned(8)))
volatile struct limine_bootloader_info_request limine_bootloader_info_request = {
    { LIMINE_COMMON_MAGIC_0, LIMINE_COMMON_MAGIC_1,
      0xf55038d8e2a1202f, 0x279426fcf5f59740 }, 0, 0
};

__attribute__((used, section(".limine_requests"), aligned(8)))
volatile struct limine_hhdm_request limine_hhdm_request = {
    { LIMINE_COMMON_MAGIC_0, LIMINE_COMMON_MAGIC_1,
      0x48dcf1cb8ad2b852, 0x63984e959a98244b }, 0, 0
};

__attribute__((used, section(".limine_requests"), aligned(8)))
volatile struct limine_paging_mode_request limine_paging_mode_request = {
    { LIMINE_COMMON_MAGIC_0, LIMINE_COMMON_MAGIC_1,
      0x95c1a0edab0944cb, 0xa4e5cb3842f7488a }, 0, 0, 0, 0, 0
};

__attribute__((used, section(".limine_requests"), aligned(8)))
volatile struct limine_memmap_request limine_memmap_request = {
    { LIMINE_COMMON_MAGIC_0, LIMINE_COMMON_MAGIC_1,
      0x67cf3d9d378a806f, 0xe304acdfc50c3c62 }, 0, 0
};

__attribute__((used, section(".limine_requests"), aligned(8)))
volatile struct limine_framebuffer_request limine_framebuffer_request = {
    { LIMINE_COMMON_MAGIC_0, LIMINE_COMMON_MAGIC_1,
      0x9d5827dcd881dd75, 0xa3148604f6fab11b }, 0, 0
};

__attribute__((used, section(".limine_requests"), aligned(8)))
volatile struct limine_module_request limine_module_request = {
    { LIMINE_COMMON_MAGIC_0, LIMINE_COMMON_MAGIC_1,
      0x3e7e279702be32af, 0xca1c4f3bd1280cee }, 0, 0
};

__attribute__((used, section(".limine_requests"), aligned(8)))
volatile struct limine_rsdp_request limine_rsdp_request = {
    { 0xc7b1dd30df4c8b88ull, 0x0a82e883a194f07bull,
      0xc5e77b6b397e7b43ull, 0x27637845accdcf3cull }, 0, 0
};

__attribute__((used, section(".limine_requests_end"), aligned(8)))
static volatile uint64_t requests_end[] = {
    0xadc0e0531bb10d03, 0x9572709f31764c62
};

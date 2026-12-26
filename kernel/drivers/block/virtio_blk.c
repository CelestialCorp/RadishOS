#include "virtio_blk.h"

#include "arch/x86_64/memory/hhdm.h"
#include "arch/x86_64/memory/paging.h"
#include "debug/log.h"
#include "drivers/device.h"
#include "drivers/pci/pci.h"
#include "mm/pmm.h"
#include "mm/vmm.h"
#include "abi/errors.h"
#include "shared/protocol.h"

/* ---- virtio-pci constants (virtio spec v1.2, transport-pci) ---- */
#define VIRTIO_PCI_CAP_VNDR 0x09u
#define VIRTIO_PCI_CAP_COMMON 1u
#define VIRTIO_PCI_CAP_NOTIFY 2u
#define VIRTIO_PCI_CAP_ISR 3u
#define VIRTIO_PCI_CAP_DEVICE 4u
#define VIRTIO_VENDOR_ID 0x1af4u
#define VIRTIO_DEVICE_BLK_MODERN 0x1042u
#define VIRTIO_DEVICE_BLK_LEGACY 0x1001u

#define VIRTIO_STATUS_ACKNOWLEDGE 0x01u
#define VIRTIO_STATUS_DRIVER 0x02u
#define VIRTIO_STATUS_DRIVER_OK 0x04u
#define VIRTIO_STATUS_FEATURES_OK 0x08u
#define VIRTIO_STATUS_FAILED 0x80u

#define VIRTIO_F_VERSION_1_HI 0x00000001u /* feature bit32 */

/* common config byte offsets (struct virtio_pci_common_cfg) */
#define CC_DEVICE_FEATURE_SELECT 0u
#define CC_DEVICE_FEATURE 4u
#define CC_DRIVER_FEATURE_SELECT 8u
#define CC_DRIVER_FEATURE 12u
#define CC_NUM_QUEUES 18u
#define CC_DEVICE_STATUS 20u
#define CC_QUEUE_SELECT 22u
#define CC_QUEUE_SIZE 24u
#define CC_QUEUE_ENABLE 28u
#define CC_QUEUE_NOTIFY_OFF 30u
#define CC_QUEUE_DESC 32u
#define CC_QUEUE_DRIVER 40u
#define CC_QUEUE_DEVICE 48u

#define VRING_DESC_F_NEXT 1u
#define VRING_DESC_F_WRITE 2u

#define VIRTIO_BLK_T_IN 0u /* read (device writes to driver) */
#define VIRTIO_BLK_S_OK 0u

#define REQUEST_QUEUE_INDEX 0u
#define QUEUE_MAX_SIZE 128u
#define SECTOR_SIZE 512u
#define MAX_SECTORS_PER_REQUEST 8u /* <= DMA_BUFFER_MAX_SIZE */
#define POLL_TIMEOUT_ITERATIONS 50000000ull

struct virtio_pci_cap {
    uint8_t cap_vndr;
    uint8_t cap_next;
    uint8_t cap_len;
    uint8_t cfg_type;
    uint8_t bar;
    uint8_t id;
    uint8_t padding[2];
    uint32_t offset;
    uint32_t length;
};

struct virtio_blk_req { /* little-endian,16 bytes */
    uint32_t type;
    uint32_t reserved;
    uint64_t sector;
} __attribute__((packed));

static struct {
    bool present;
    bool initialized;
    uint8_t *mmio;          /* mapped common-cfg window base */
    uint64_t mmio_size;     /* mapped bytes */
    uint8_t *common;        /* common cfg inside window */
    uint8_t *notify;        /* notify region inside window */
    uint32_t notify_multiplier;
    uint32_t notify_length;
    uint8_t *device_cfg;    /* device-specific cfg inside window */
    uint64_t capacity;      /* sectors */
    uint64_t block_size;
    uint16_t queue_size;
    uint16_t queue_notify_off;
    dma_buffer_t *desc_ring;
    dma_buffer_t *avail_ring;
    dma_buffer_t *used_ring;
    dma_buffer_t *request;  /* header(16)+pad+status(1) staging */
    volatile uint16_t last_used;
    bool busy;
    device_object_t *device;
} blk;

/* ---------- tiny volatile MMIO accessors ---------- */
static uint32_t mmio_read32(const uint8_t *base, uint32_t offset)
{
    return *(volatile const uint32_t *)(base + offset);
}
static uint16_t mmio_read16(const uint8_t *base, uint32_t offset)
{
    return *(volatile const uint16_t *)(base + offset);
}
static uint8_t mmio_read8(const uint8_t *base, uint32_t offset)
{
    return *(volatile const uint8_t *)(base + offset);
}
static void mmio_write32(uint8_t *base, uint32_t offset, uint32_t value)
{
    *(volatile uint32_t *)(base + offset) = value;
}
static void mmio_write16(uint8_t *base, uint32_t offset, uint16_t value)
{
    *(volatile uint16_t *)(base + offset) = value;
}
static void mmio_write8(uint8_t *base, uint32_t offset, uint8_t value)
{
    *(volatile uint8_t *)(base + offset) = value;
}
static void compiler_barrier(void)
{
    __asm__ volatile("" ::: "memory");
}

/* ---------- ring index helpers (byte offsets into DMA pages) ---------- */
static uint16_t avail_idx(const dma_buffer_t *ring)
{
    return mmio_read16((const uint8_t *)ring->virt, 2);
}
static void avail_set_ring(const dma_buffer_t *ring, uint16_t index,
                           uint16_t value)
{
    mmio_write16((uint8_t *)ring->virt, 4u + 2u * (index % blk.queue_size),
                 value);
}
static void avail_bump_idx(const dma_buffer_t *ring, uint16_t value)
{
    mmio_write16((uint8_t *)ring->virt, 2, value);
    compiler_barrier();
}
static uint16_t used_idx(const dma_buffer_t *ring)
{
    return mmio_read16((const uint8_t *)ring->virt, 2);
}
static uint32_t used_ring_id(const dma_buffer_t *ring, uint16_t index)
{
    return mmio_read32((const uint8_t *)ring->virt,
                       4u + 8u * (index % blk.queue_size));
}
static uint32_t used_ring_len(const dma_buffer_t *ring, uint16_t index)
{
    return mmio_read32((const uint8_t *)ring->virt,
                       8u + 8u * (index % blk.queue_size));
}

/* ---------- descriptor writers ---------- */
static void desc_set(const dma_buffer_t *ring, uint16_t index, uint64_t addr,
                     uint32_t len, uint16_t flags, uint16_t next)
{
    uint8_t *base = (uint8_t *)ring->virt + 16u * index;
    *(volatile uint64_t *)(base + 0) = addr;
    *(volatile uint32_t *)(base + 8) = len;
    *(volatile uint16_t *)(base + 12) = flags;
    *(volatile uint16_t *)(base + 14) = next;
    compiler_barrier();
}

/* ---------- PCI helpers ---------- */
static void pci_enable_bus_master(const pci_device_t *device)
{
    uint16_t command = pci_config_read16(device->bus, device->device,
                                         device->function, 0x04u);
    command |= 0x0006u; /* memory space + bus master */
    pci_config_write32(device->bus, device->device, device->function, 0x04u,
                       command);
}

static bool read_bar(const pci_device_t *device, uint8_t bar_index,
                     uint64_t *address, uint64_t *size)
{
    uint8_t offset = (uint8_t)(0x10u + 4u * bar_index);
    uint32_t low = pci_config_read32(device->bus, device->device,
                                     device->function, offset);
    if ((low & 1u) != 0u) return false;        /* I/O BAR: unsupported */
    bool is_64 = ((low >> 1) & 3u) == 2u;
    uint32_t high = 0;
    if (is_64 && bar_index == 5u) return false; /* 64-bit BAR needs a pair */
    if (is_64)
        high = pci_config_read32(device->bus, device->device,
                                 device->function, (uint8_t)(offset + 4u));
    uint64_t base = ((uint64_t)high << 32) | (low & 0xfffffff0u);

    /* size probing: write all-ones to both dwords, read back, restore */
    pci_config_write32(device->bus, device->device, device->function, offset,
                       0xffffffffu);
    if (is_64)
        pci_config_write32(device->bus, device->device, device->function,
                           (uint8_t)(offset + 4u), 0xffffffffu);
    uint32_t size_low = pci_config_read32(device->bus, device->device,
                                          device->function, offset);
    uint32_t size_high = 0;
    if (is_64)
        size_high = pci_config_read32(device->bus, device->device,
                                      device->function, (uint8_t)(offset + 4u));
    pci_config_write32(device->bus, device->device, device->function, offset,
                       low);
    if (is_64)
        pci_config_write32(device->bus, device->device, device->function,
                           (uint8_t)(offset + 4u), high);
    uint64_t mask = ((uint64_t)size_high << 32) | (size_low & 0xfffffff0u);
    if (mask == 0u || base == 0u || (base & 0xfffu) != 0u) return false;
    uint64_t bar_size = ~mask + 1u;
    if (bar_size < 0x1000u || bar_size > 0x100000u ||
        (bar_size & (bar_size - 1u)) != 0u) return false;
    *address = base;
    *size = bar_size;
    return true;
}

static bool find_virtio_cap(const pci_device_t *device, uint8_t cfg_type,
                            uint8_t *bar_out, uint32_t *offset_out,
                            uint32_t *length_out, uint32_t *multiplier_out)
{
    uint8_t pointer = pci_config_read8(device->bus, device->device,
                                       device->function, 0x34u);
    if (pointer == 0u || pointer < 0x40u || pointer > 0xfcu ||
        (pointer & 3u) != 0u)
        return false;
    uint8_t current = pointer;
    for (uint32_t guard = 0; current != 0u && guard < 64u; ++guard) {
        uint8_t id = pci_config_read8(device->bus, device->device,
                                      device->function, current);
        uint8_t next = pci_config_read8(device->bus, device->device,
                                        device->function, (uint8_t)(current + 1u));
        if (id == VIRTIO_PCI_CAP_VNDR) {
            uint8_t pci_cap_length = pci_config_read8(
                device->bus, device->device, device->function,
                (uint8_t)(current + 2u));
            if (pci_cap_length < 4u ||
                (uint16_t)current + pci_cap_length > 256u)
                return false;
            uint8_t type = pci_config_read8(device->bus, device->device,
                                            device->function,
                                            (uint8_t)(current + 3u));
            if (type == cfg_type) {
                uint8_t required_length = multiplier_out != 0 ? 20u : 16u;
                if (pci_cap_length < required_length) return false;
                uint8_t bar = pci_config_read8(device->bus, device->device,
                                               device->function,
                                               (uint8_t)(current + 4u));
                uint32_t cap_offset = pci_config_read32(
                    device->bus, device->device, device->function,
                    (uint8_t)(current + 8u));
                uint32_t cap_length = pci_config_read32(
                    device->bus, device->device, device->function,
                    (uint8_t)(current + 12u));
                if (bar > 5u || cap_length == 0u) return false;
                *bar_out = bar;
                *offset_out = cap_offset;
                *length_out = cap_length;
                if (multiplier_out != 0) {
                    *multiplier_out = pci_config_read32(
                        device->bus, device->device, device->function,
                        (uint8_t)(current + 16u));
                }
                return true;
            }
        }
        if (next == 0u) return false;
        if (next < 0x40u || next > 0xfcu || (next & 3u) != 0u)
            return false;
        current = next;
    }
    return false;
}
/* ---------- feature negotiation and queue setup ---------- */
static bool negotiate_and_configure(void)
{
    uint8_t *common = blk.common;
    /* reset + acknowledge + driver */
    mmio_write8(common, CC_DEVICE_STATUS, 0);
    mmio_write8(common, CC_DEVICE_STATUS, VIRTIO_STATUS_ACKNOWLEDGE);
    mmio_write8(common, CC_DEVICE_STATUS,
                (uint8_t)(VIRTIO_STATUS_ACKNOWLEDGE | VIRTIO_STATUS_DRIVER));

    /* read device features; require VIRTIO_F_VERSION_1, accept it */
    mmio_write32(common, CC_DEVICE_FEATURE_SELECT, 0);
    uint32_t feature_lo = mmio_read32(common, CC_DEVICE_FEATURE);
    mmio_write32(common, CC_DEVICE_FEATURE_SELECT, 1);
    uint32_t feature_hi = mmio_read32(common, CC_DEVICE_FEATURE);
    if ((feature_hi & VIRTIO_F_VERSION_1_HI) == 0u) {
        mmio_write8(common, CC_DEVICE_STATUS, VIRTIO_STATUS_FAILED);
        return false;
    }
    (void)feature_lo; /* no legacy low features are negotiated */
    mmio_write32(common, CC_DRIVER_FEATURE_SELECT, 0);
    mmio_write32(common, CC_DRIVER_FEATURE, 0);
    mmio_write32(common, CC_DRIVER_FEATURE_SELECT, 1);
    mmio_write32(common, CC_DRIVER_FEATURE, VIRTIO_F_VERSION_1_HI);

    mmio_write8(common, CC_DEVICE_STATUS,
                (uint8_t)(VIRTIO_STATUS_ACKNOWLEDGE | VIRTIO_STATUS_DRIVER |
                          VIRTIO_STATUS_FEATURES_OK));
    uint8_t status = mmio_read8(common, CC_DEVICE_STATUS);
    if ((status & VIRTIO_STATUS_FEATURES_OK) == 0u) {
        mmio_write8(common, CC_DEVICE_STATUS, VIRTIO_STATUS_FAILED);
        return false;
    }

    uint16_t num_queues = mmio_read16(common, CC_NUM_QUEUES);
    if (num_queues == 0u) {
        mmio_write8(common, CC_DEVICE_STATUS, VIRTIO_STATUS_FAILED);
        return false;
    }

    mmio_write16(common, CC_QUEUE_SELECT, REQUEST_QUEUE_INDEX);
    uint16_t size = mmio_read16(common, CC_QUEUE_SIZE);
    if (size == 0u) {
        mmio_write8(common, CC_DEVICE_STATUS, VIRTIO_STATUS_FAILED);
        return false;
    }
    if (size > QUEUE_MAX_SIZE) size = QUEUE_MAX_SIZE;
    /* queue size must stay a power of two */
    uint16_t pow2 = 1;
    while ((uint16_t)(pow2 << 1) <= size) pow2 <<= 1;
    size = pow2;
    mmio_write16(common, CC_QUEUE_SIZE, size);
    blk.queue_size = size;
    blk.queue_notify_off = mmio_read16(common, CC_QUEUE_NOTIFY_OFF);
    uint64_t notify_offset =
        (uint64_t)blk.notify_multiplier * (uint64_t)blk.queue_notify_off;
    if (blk.notify_multiplier == 0u || (notify_offset & 1u) != 0u ||
        notify_offset > blk.notify_length ||
        blk.notify_length - notify_offset < sizeof(uint16_t)) {
        mmio_write8(common, CC_DEVICE_STATUS, VIRTIO_STATUS_FAILED);
        return false;
    }

    /* ring memory: dedicated DMA pages with explicit direction */
    /* round up to the DMA buffer alignment; the device only touches
     * the real ring bytes and ignores the padding */
    uint64_t desc_bytes = (uint64_t)size * 16u;
    uint64_t avail_bytes = (4u + 2u * (uint64_t)size + 7u) & ~7u;
    uint64_t used_bytes = (4u + 8u * (uint64_t)size + 7u) & ~7u;
    blk.desc_ring = dma_buffer_alloc(desc_bytes, DMA_DIRECTION_DEVICE_READ);
    blk.avail_ring = dma_buffer_alloc(avail_bytes, DMA_DIRECTION_DEVICE_READ);
    blk.used_ring = dma_buffer_alloc(used_bytes, DMA_DIRECTION_DEVICE_WRITE);
    blk.request = dma_buffer_alloc(24, DMA_DIRECTION_BIDIRECTIONAL);
    if (blk.desc_ring == 0 || blk.avail_ring == 0 || blk.used_ring == 0 ||
        blk.request == 0) {
        mmio_write8(common, CC_DEVICE_STATUS, VIRTIO_STATUS_FAILED);
        return false;
    }

    /* queue addresses are programmed only after the ring DMA buffers
     * are allocated and validated (ADR 0006 ordering) */
    mmio_write32(common, CC_QUEUE_DESC, (uint32_t)blk.desc_ring->phys);
    mmio_write32(common, CC_QUEUE_DESC + 4,
                 (uint32_t)(blk.desc_ring->phys >> 32));
    mmio_write32(common, CC_QUEUE_DRIVER, (uint32_t)blk.avail_ring->phys);
    mmio_write32(common, CC_QUEUE_DRIVER + 4,
                 (uint32_t)(blk.avail_ring->phys >> 32));
    mmio_write32(common, CC_QUEUE_DEVICE, (uint32_t)blk.used_ring->phys);
    mmio_write32(common, CC_QUEUE_DEVICE + 4,
                 (uint32_t)(blk.used_ring->phys >> 32));
    mmio_write16(common, CC_QUEUE_ENABLE, 1);

    mmio_write8(common, CC_DEVICE_STATUS,
                (uint8_t)(VIRTIO_STATUS_ACKNOWLEDGE | VIRTIO_STATUS_DRIVER |
                          VIRTIO_STATUS_FEATURES_OK |
                          VIRTIO_STATUS_DRIVER_OK));
    return true;
}

static bool read_device_capacity(void)
{
    if (blk.device_cfg == 0) return false;
    uint32_t low = mmio_read32(blk.device_cfg, 0);
    uint32_t high = mmio_read32(blk.device_cfg, 4);
    blk.capacity = ((uint64_t)high << 32) | low;
    if (blk.capacity == 0u) return false;
    blk.block_size = SECTOR_SIZE; /* virtio-blk:512-byte sectors */
    return true;
}

bool virtio_blk_init(void)
{
    if (blk.initialized) return blk.present;
    blk.initialized = true;
    blk.present = false;

    size_t index = pci_find_device(VIRTIO_VENDOR_ID, VIRTIO_DEVICE_BLK_MODERN);
    if (index == SIZE_MAX) {
        size_t legacy = pci_find_device(VIRTIO_VENDOR_ID,
                                        VIRTIO_DEVICE_BLK_LEGACY);
        if (legacy != SIZE_MAX)
            log_warn("virtio-blk: legacy function unsupported");
        return false;
    }
    const pci_device_t *device = pci_device_get(index);

    /* Locate the virtio structure capabilities first: they name the
     * BAR that carries the modern MMIO regions (QEMU puts them on
     * BAR1 when MSI-X occupies BAR0). */
    uint8_t bar_common = 0, bar_notify = 0, bar_device = 0;
    uint32_t off_common = 0, len_common = 0;
    uint32_t off_notify = 0, len_notify = 0, multiplier = 0;
    uint32_t off_device = 0, len_device = 0;
    if (!find_virtio_cap(device, VIRTIO_PCI_CAP_COMMON, &bar_common,
                         &off_common, &len_common, 0) ||
        len_common < 60u) {
        log_warn("virtio-blk: common cfg capability missing");
        return false;
    }
    if (!find_virtio_cap(device, VIRTIO_PCI_CAP_NOTIFY, &bar_notify,
                         &off_notify, &len_notify, &multiplier)) {
        log_warn("virtio-blk: notify capability missing");
        return false;
    }
    if (!find_virtio_cap(device, VIRTIO_PCI_CAP_DEVICE, &bar_device,
                         &off_device, &len_device, 0) ||
        len_device < 8u) {
        log_warn("virtio-blk: device cfg capability missing");
        return false;
    }
    if (bar_common != bar_notify || bar_common != bar_device) {
        log_warn("virtio-blk: capabilities span multiple BARs");
        return false;
    }
    if ((off_common & 3u) != 0u || (off_notify & 1u) != 0u ||
        (off_device & 3u) != 0u) {
        log_warn("virtio-blk: capability region alignment invalid");
        return false;
    }

    uint64_t bar_phys = 0, bar_size = 0;
    if (!read_bar(device, bar_common, &bar_phys, &bar_size)) {
        log_warn("virtio-blk: capability BAR unavailable");
        return false;
    }
    uint64_t map_bytes = bar_size;
    if (map_bytes > (uint64_t)VIRTIO_MMIO_WINDOW_PAGES * 4096u)
        map_bytes = (uint64_t)VIRTIO_MMIO_WINDOW_PAGES * 4096u;
    if (bar_phys > UINT64_MAX - map_bytes) {
        log_warn("virtio-blk: BAR physical range overflows");
        return false;
    }
    for (uint64_t page = 0; page < map_bytes; page += 4096u) {
        if (!vmm_map_mmio(VIRTIO_MMIO_WINDOW_BASE + page, bar_phys + page,
                          X86_PAGE_WRITE | X86_PAGE_CACHE_DISABLE |
                              X86_PAGE_NO_EXECUTE)) {
            log_warn("virtio-blk: MMIO map failed");
            return false;
        }
    }
    blk.mmio = (uint8_t *)VIRTIO_MMIO_WINDOW_BASE;
    blk.mmio_size = map_bytes;

    if (off_common > map_bytes || len_common > map_bytes - off_common ||
        off_notify > map_bytes || len_notify > map_bytes - off_notify ||
        off_device > map_bytes || len_device > map_bytes - off_device) {
        log_warn("virtio-blk: capability outside mapped BAR");
        return false;
    }
    blk.common = blk.mmio + off_common;
    blk.notify = blk.mmio + off_notify;
    blk.device_cfg = blk.mmio + off_device;
    blk.notify_multiplier = multiplier;
    blk.notify_length = len_notify;

    if (!negotiate_and_configure()) {
        log_warn("virtio-blk: configuration failed");
        return false;
    }
    if (!read_device_capacity()) {
        log_warn("virtio-blk: capacity unreadable");
        return false;
    }

    /* bus mastering only now that the DMA path is validated (ADR 0006) */
    pci_enable_bus_master(device);

    blk.device = device_object_create(RADISH_DEVICE_VIRTIO_BLOCK, 0,
                                      blk.block_size, blk.capacity);
    if (blk.device == 0) return false;
    blk.present = true;
    log_info("RADISHOS:M5:VIRTIO:PROBED");
    return true;
}

bool virtio_blk_present(void) { return blk.present; }

uint64_t virtio_blk_capacity_sectors(void) { return blk.capacity; }

uint64_t virtio_blk_block_size(void) { return blk.block_size; }

kernel_object_t *virtio_blk_device_object(void)
{
    if (blk.device == 0) return 0;
    return &blk.device->object;
}

int64_t virtio_blk_read(uint64_t sector, uint32_t count,
                        dma_buffer_t *buffer)
{
    if (!blk.present) return RADISH_ERR_STATE;
    if (buffer == 0 || !buffer->allocated) return RADISH_ERR_INVALID;
    if (count == 0u || count > MAX_SECTORS_PER_REQUEST)
        return RADISH_ERR_INVALID;
    if ((count * SECTOR_SIZE) > buffer->size) return RADISH_ERR_INVALID;
    if ((buffer->phys & (SECTOR_SIZE - 1u)) != 0u) return RADISH_ERR_INVALID;
    if (sector > UINT64_MAX - count) return RADISH_ERR_INVALID;
    if (blk.busy) return RADISH_ERR_STATE;
    if (dma_buffer_in_flight(buffer)) return RADISH_ERR_STATE;
    if (!dma_buffer_allows(buffer, DMA_DIRECTION_DEVICE_WRITE))
        return RADISH_ERR_DENIED;
    if (!dma_buffer_submit(buffer)) return RADISH_ERR_STATE;

    /* staging: header(16) + status(1) in one BIDIRECTIONAL page */
    if (!dma_buffer_submit(blk.request)) {
        (void)dma_buffer_complete(buffer);
        return RADISH_ERR_STATE;
    }
    uint8_t *staging = (uint8_t *)blk.request->virt;
    struct virtio_blk_req *header = (struct virtio_blk_req *)staging;
    header->type = VIRTIO_BLK_T_IN;
    header->reserved = 0;
    header->sector = sector;
    staging[16] = 0xffu; /* status: no completion yet */

    blk.busy = true;

    /* chain: header -> data -> status */
    desc_set(blk.desc_ring, 0, blk.request->phys, 16u, VRING_DESC_F_NEXT, 1);
    desc_set(blk.desc_ring, 1, buffer->phys, count * SECTOR_SIZE,
             VRING_DESC_F_WRITE | VRING_DESC_F_NEXT, 2);
    desc_set(blk.desc_ring, 2, blk.request->phys + 16u, 1u,
             VRING_DESC_F_WRITE, 0);
    uint16_t head = avail_idx(blk.avail_ring);
    avail_set_ring(blk.avail_ring, head, 0);
    avail_bump_idx(blk.avail_ring, (uint16_t)(head + 1u));

    /* notify the queue (32-bit write at notify cap + multiplier*off) */
    uint32_t notify_offset =
        blk.notify_multiplier * (uint32_t)blk.queue_notify_off;
    /* Without VIRTIO_F_NOTIFICATION_DATA the transport notification
     * is the 16-bit queue index, not a 32-bit write. */
    mmio_write16(blk.notify, notify_offset, REQUEST_QUEUE_INDEX);

    /* bounded polling for completion (no interrupts in M5) */
    uint16_t used = used_idx(blk.used_ring);
    uint64_t spins = 0;
    while (used == blk.last_used) {
        if (++spins > POLL_TIMEOUT_ITERATIONS) {
            /* Timeout is not proof that the device stopped DMA. Fail the
             * driver closed and keep both pages pinned/in-flight; freeing
             * either buffer here could permit DMA into reallocated memory. */
            blk.busy = false;
            blk.present = false;
            mmio_write8(blk.common, CC_DEVICE_STATUS, VIRTIO_STATUS_FAILED);
            log_warn("virtio-blk: completion timeout; DMA buffers pinned");
            return RADISH_ERR_STATE;
        }
        __asm__ volatile("pause");
        used = used_idx(blk.used_ring);
    }
    uint16_t completion_count = (uint16_t)(used - blk.last_used);
    if (completion_count != 1u || used_ring_id(blk.used_ring, blk.last_used) != 0u) {
        /* An unexpected completion does not prove ownership of our
         * request was returned. Disable further I/O and pin both pages. */
        blk.busy = false;
        blk.present = false;
        mmio_write8(blk.common, CC_DEVICE_STATUS, VIRTIO_STATUS_FAILED);
        log_warn("virtio-blk: unexpected completion; DMA buffers pinned");
        return RADISH_ERR_STATE;
    }
    uint32_t completion_length = used_ring_len(blk.used_ring, blk.last_used);
    blk.last_used = used;
    blk.busy = false;

    uint8_t status = staging[16];
    (void)dma_buffer_complete(blk.request);
    (void)dma_buffer_complete(buffer);
    uint32_t data_length = count * SECTOR_SIZE;
    if (status != VIRTIO_BLK_S_OK) {
        /* A failed request may have written a partial data buffer before
         * reporting status. It is still a completed request, but the
         * reported length must not exceed the submitted writable chain. */
        if (completion_length > data_length + 1u) return RADISH_ERR_STATE;
        return RADISH_ERR_IO;
    }
    /* The writable data descriptor must be fully completed. The status
     * byte may or may not be included in the reported used length. */
    if (completion_length < data_length ||
        completion_length > data_length + 1u)
        return RADISH_ERR_STATE;
    return RADISH_OK;
}

#include "ioapic.h"

#include "apic.h"
#include "../cpu/idt.h"
#include "../cpu/msr.h"
#include "debug/log.h"
#include "debug/format.h"
#include "debug/serial.h"
#include "mm/vmm.h"
#include "mm/pmm.h"
#include "boot/boot_info.h"
#include <kernel/error.h>
#include <kernel/limits.h>

/* ---- stato dell'I/O APIC -------------------------------------------- */

static bool ioapic_enabled;
static volatile uint32_t *ioapic_mmio;
static uint32_t ioapic_id;
static uint32_t ioapic_max_redirection;
static uint32_t ioapic_gsi_base;

static ioapic_irq_t ioapic_irqs[IOAPIC_MAX_IRQS];
static uint32_t ioapic_irq_count;

/* ---- accesso ai registri I/O APIC (indiretto) ----------------------- */

static void ioapic_write_reg(uint32_t reg, uint32_t value)
{
    if (ioapic_mmio == 0) return;
    ioapic_mmio[IOAPIC_REG_SELECT / 4u] = reg;
    /* Ordering: il selettore deve essere visibile prima del dato. */
    __asm__ volatile ("" ::: "memory");
    ioapic_mmio[IOAPIC_REG_WINDOW / 4u] = value;
}

static uint32_t ioapic_read_reg(uint32_t reg)
{
    if (ioapic_mmio == 0) return 0xffffffffu;
    ioapic_mmio[IOAPIC_REG_SELECT / 4u] = reg;
    __asm__ volatile ("" ::: "memory");
    return ioapic_mmio[IOAPIC_REG_WINDOW / 4u];
}

/* ---- mappatura MMIO ------------------------------------------------- */

static bool ioapic_map_mmio(uint32_t physical_address, uint32_t length)
{
    if (physical_address == 0 || length == 0) return false;
    if (physical_address > UINT64_MAX - length) return false;

    /* Finestra MMIO dedicata nello spazio dinamico del kernel,
     * coerente con l'approccio usato da virtio_blk (ADR 0008:
     * indirizzi fixed in higher-half). */
    const uint64_t mmio_window_base = 0xffffffff00200000ull;
    const uint64_t mmio_window_size = 0x100000ull; /* 1 MiB finestra */

    if (length > mmio_window_size) return false;

    uint64_t pages = (length + KERNEL_PAGE_SIZE - 1u) / KERNEL_PAGE_SIZE;
    for (uint64_t p = 0; p < pages; ++p) {
        uint64_t page_phys = physical_address + p * KERNEL_PAGE_SIZE;
        uint64_t page_virt = mmio_window_base + p * KERNEL_PAGE_SIZE;
        if ((page_phys & ((uint64_t)KERNEL_PAGE_SIZE - 1u)) != 0u) return false;
        if (!vmm_map_mmio(page_virt, page_phys,
                          X86_PAGE_WRITE | X86_PAGE_CACHE_DISABLE |
                              X86_PAGE_NO_EXECUTE)) {
            log_error("IOAPIC: MMIO map failed for page 0x");
            kprint_hex(page_phys);
            serial_write("\n");
            return false;
        }
    }

    ioapic_mmio = (volatile uint32_t *)(uintptr_t)mmio_window_base;
    return true;
}

/* ---- inizializzazione ---------------------------------------------- */

bool ioapic_init(void)
{
    ioapic_enabled = false;
    ioapic_mmio = 0;
    ioapic_id = 0;
    ioapic_max_redirection = 0;
    ioapic_gsi_base = 0u;
    ioapic_irq_count = 0;

    const acpi_info_t *acpi = acpi_info_get();
    if (acpi == 0 || acpi->ioapic_count == 0u) {
        log_warn("IOAPIC: nessuna istanza ACPI trovata");
        return false;
    }

    /* Usa la prima I/O APIC trovata (M6 single-IOAPIC). */
    uint32_t mmio_address = acpi->ioapics[0].mmio_address;
    uint32_t gsi_base = acpi->ioapics[0].gsi_base;
    ioapic_gsi_base = gsi_base;

    log_info("IOAPIC: MMIO fisico=0x");
    kprint_hex(mmio_address);
    serial_write("\n");

    if (!ioapic_map_mmio(mmio_address, 4096u)) {
        log_error("IOAPIC: mappatura MMIO fallita");
        return false;
    }

    /* Leggi ID e versione. */
    uint32_t id_reg = ioapic_read_reg(IOAPIC_REG_ID);
    ioapic_id = (id_reg >> 24) & 0xffu;

    uint32_t ver_reg = ioapic_read_reg(IOAPIC_REG_VERSION);
    ioapic_max_redirection = ((ver_reg >> 16) & 0xffu);

    log_info("IOAPIC: id=");
    kprint_hex(ioapic_id);
    log_info(" max_redirection=");
    kprint_u64(ioapic_max_redirection);
    serial_write("\n");

    if (ioapic_max_redirection == 0xffu) {
        log_error("IOAPIC: lettura versione fallita (0xff)");
        return false;
    }

    /* Mascherare tutte le redirection entries all'avvio. */
    for (uint32_t i = 0; i <= ioapic_max_redirection && i < IOAPIC_MAX_IRQS;
         ++i) {
        uint32_t low = ioapic_read_reg(IOAPIC_REDIRECT_BASE + 2 * i);
        low |= (1u << IOAPIC_RTEL_MASK_SHIFT); /* mask */
        low &= ~IOAPIC_RTEL_VECTOR_MASK; /* vector = 0 */
        ioapic_write_reg(IOAPIC_REDIRECT_BASE + 2 * i, low);
        ioapic_write_reg(IOAPIC_REDIRECT_BASE + 2 * i + 1, 0u);

        ioapic_irqs[i].gsi = gsi_base + i;
        ioapic_irqs[i].vector = 0;
        ioapic_irqs[i].state = IOAPIC_IRQ_DISABLED;
        ioapic_irqs[i].enabled = false;
        ioapic_irqs[i].masked = true;
        ioapic_irqs[i].apic_id = 0;
        ioapic_irq_count++;
    }

    ioapic_enabled = true;
    log_info("IOAPIC: inizializzato (linee=");
    kprint_u64(ioapic_irq_count);
    serial_write(")\n");
    return true;
}

bool ioapic_present(void) { return ioapic_enabled; }

/* ---- configurazione linee IRQ -------------------------------------- */

static bool ioapic_gsi_to_index(uint32_t gsi, uint32_t *out_index)
{
    if (out_index == 0 || gsi < ioapic_gsi_base) return false;
    uint32_t index = gsi - ioapic_gsi_base;
    if (!ioapic_enabled || index >= IOAPIC_MAX_IRQS ||
        index >= ioapic_irq_count)
        return false;
    *out_index = index;
    return true;
}

bool ioapic_configure_irq(uint32_t irq, uint32_t vector, uint8_t apic_id,
                          bool masked)
{
    uint32_t index = 0u;
    if (!ioapic_gsi_to_index(irq, &index) || vector > 0xffu)
        return false;

    uint32_t low = 0u;
    low |= (uint32_t)(vector & IOAPIC_RTEL_VECTOR_MASK);
    low |= (uint32_t)(IOAPIC_DELIVERY_FIXED << IOAPIC_RTEL_DELIVERY_MODE_SHIFT);
    /* Destinazione fisica (dest mode = 0). */
    low |= (0u << IOAPIC_RTEL_DEST_MODE_SHIFT);
    /* Polarity attivo alto (0). */
    if (masked) low |= (1u << IOAPIC_RTEL_MASK_SHIFT);

    uint32_t high = ((uint32_t)apic_id << 24) & 0xff000000u;

    ioapic_write_reg(IOAPIC_REDIRECT_BASE + 2 * index, low);
    ioapic_write_reg(IOAPIC_REDIRECT_BASE + 2 * index + 1, high);

    ioapic_irqs[index].gsi = index;
    ioapic_irqs[index].vector = (uint32_t)vector;
    ioapic_irqs[index].state = masked ? IOAPIC_IRQ_MASKED : IOAPIC_IRQ_ENABLED;
    ioapic_irqs[index].enabled = !masked;
    ioapic_irqs[index].masked = masked;
    ioapic_irqs[index].apic_id = apic_id;
    return true;
}

bool ioapic_mask_irq(uint32_t irq)
{
    uint32_t index = 0u;
    if (!ioapic_gsi_to_index(irq, &index))
        return false;
    uint32_t low = ioapic_read_reg(IOAPIC_REDIRECT_BASE + 2 * index);
    low |= (1u << IOAPIC_RTEL_MASK_SHIFT);
    ioapic_write_reg(IOAPIC_REDIRECT_BASE + 2 * index, low);
    ioapic_irqs[index].state = IOAPIC_IRQ_MASKED;
    ioapic_irqs[index].masked = true;
    return true;
}

bool ioapic_unmask_irq(uint32_t irq)
{
    uint32_t index = 0u;
    if (!ioapic_gsi_to_index(irq, &index))
        return false;
    uint32_t low = ioapic_read_reg(IOAPIC_REDIRECT_BASE + 2 * index);
    low &= ~(1u << IOAPIC_RTEL_MASK_SHIFT);
    ioapic_write_reg(IOAPIC_REDIRECT_BASE + 2 * index, low);
    ioapic_irqs[index].state = IOAPIC_IRQ_ENABLED;
    ioapic_irqs[index].masked = false;
    ioapic_irqs[index].enabled = true;
    return true;
}

void ioapic_eoi(uint32_t irq)
{
    (void)irq;
    /* L'EOI e' gestito dal Local APIC (x86_apic_eoi) che riceve
     * l'EOI dal gestore di interrupt quando un'IRQ e' consegnata.
     * L'I/O APIC non ha un registro EOI proprio: la consegna e'
     * edge-triggered o level-triggered e il Local APIC gestisce
     * l'EOI per le interrupt ricevute. */
}

bool ioapic_irq_state(uint32_t irq, ioapic_irq_state_t *out_state)
{
    uint32_t index = 0u;
    if (!ioapic_gsi_to_index(irq, &index) || out_state == 0)
        return false;
    *out_state = ioapic_irqs[index].state;
    return true;
}

void ioapic_dump_state(void)
{
    if (!ioapic_enabled) return;
    log_info("IOAPIC: stato linee:\n");
    for (uint32_t i = 0; i < ioapic_irq_count; ++i) {
        log_info("  IRQ=");
        kprint_u64(i);
        log_info(" gsi=");
        kprint_u64(ioapic_irqs[i].gsi);
        log_info(" vector=");
        kprint_u64(ioapic_irqs[i].vector);
        log_info(" state=");
        kprint_u64((uint64_t)ioapic_irqs[i].state);
        serial_write("\n");
    }
}

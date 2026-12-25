#include "acpi.h"

#include "boot/limine_requests.h"
#include "boot/boot_info.h"
#include "arch/x86_64/memory/hhdm.h"
#include "debug/log.h"
#include "debug/format.h"
#include "debug/serial.h"
#include "mm/pmm.h"
#include "mm/vmm.h"
#include <kernel/error.h>
#include <kernel/limits.h>

static acpi_info_t acpi_info;
/* System Description Table located during acpi_init (HHDM pointer and
 * its validated header length), retained so acpi_find_table can scan
 * it later without repeating RSDP discovery. */
static void *acpi_sdt_address;
static uint32_t acpi_sdt_length;

/* ---- low-level helpers ------------------------------------------------ */

static uint8_t acpi_checksum8(const uint8_t *data, size_t length)
{
    uint8_t sum = 0;
    for (size_t i = 0; i < length; ++i)
        sum = (uint8_t)(sum + data[i]);
    return sum;
}

static bool acpi_signature_match(const void *address, const char *signature,
                                 size_t length)
{
    if (address == 0 || signature == 0) return false;
    size_t sig_len = 0;
    while (signature[sig_len] != 0 && sig_len < length) ++sig_len;
    for (size_t i = 0; i < sig_len; ++i) {
        if (((const char *)address)[i] != signature[i]) return false;
    }
    return true;
}

/* Validate an ACPI table header: signature, length, checksum. `address`
 * must be a valid kernel virtual (HHDM) pointer. `length` is the number
 * of bytes of the whole table (>= sizeof(acpi_table_header_t)). */
bool acpi_table_validate(const void *address, uint32_t length)
{
    if (address == 0 || length < (uint32_t)sizeof(acpi_table_header_t))
        return false;

    const acpi_table_header_t *header = (const acpi_table_header_t *)address;

    /* Length must be plausible and cover the header. */
    if (header->length < (uint32_t)sizeof(acpi_table_header_t))
        return false;
    if (length < header->length) return false;

    /* Checksum over the whole table must be zero. */
    if (acpi_checksum8((const uint8_t *)address, header->length) != 0u)
        return false;

    return true;
}

static bool acpi_rsdp_validate(const acpi_rsdp_t *rsdp, size_t max_length)
{
    if (rsdp == 0) return false;
    if (!acpi_signature_match(rsdp, ACPI_SIG_RSDP, 8)) return false;

    /* Checksum over the first 20 bytes (RSDP 1.0 part). */
    if (acpi_checksum8((const uint8_t *)rsdp, 20) != 0u) return false;

    if (rsdp->revision >= ACPI_REVISION_2) {
        if (max_length < (size_t)rsdp->length) return false;
        if (rsdp->length < 36u) return false;
        /* Extended checksum over the full 2.0+ descriptor. */
        if (acpi_checksum8((const uint8_t *)rsdp, (size_t)rsdp->length) != 0u)
            return false;
    }
    return true;
}

static bool acpi_map_phys(uint64_t physical, uint64_t length, void **out_virt)
{
    if (physical == 0 || length == 0) return false;
    if (physical > UINT64_MAX - length) return false;

    const boot_info_t *info = boot_info_get();
    if (info == 0) return false;

    uint64_t virt;
    /* Limine puo restituire l'indirizzo RSDP gia mappato nello spazio
     * HHDM (virtuale kernel) oppure come indirizzo fisico grezzo.
     * Riconosciamo il primo caso: se l'indirizzo e' gia nell'offset HHDM,
     * lo usiamo direttamente; altrimenti applichiamo l'offset. */
    if (physical >= info->hhdm_offset &&
        physical < info->hhdm_offset + (1ull << 36)) {
        virt = physical;
    } else {
        if (physical > UINT64_MAX - info->hhdm_offset) return false;
        virt = info->hhdm_offset + physical;
    }

    /* Sanity: l'indirizzo deve essere nella meta kernel (bit 63 = 1
     * o range canonico superiore). Rifiutiamo puntatori firmware non
     * validati per evitare dereferenziazioni pericolose. */
    if ((virt >> 63) != 1ull && (virt >> 47) != 0x1ffffull) {
        return false;
    }
    *out_virt = (void *)(uintptr_t)virt;
    return true;
}

static bool acpi_find_in_sdt(void *sdt_address, uint32_t sdt_length,
                             const char *signature, void **out_address)
{
    if (sdt_address == 0 || signature == 0 || out_address == 0)
        return false;

    if (!acpi_table_validate(sdt_address, sdt_length)) return false;

    const acpi_table_header_t *header = (const acpi_table_header_t *)sdt_address;

    /* If this SDT itself matches the signature, return it. */
    if (acpi_signature_match(sdt_address, signature, 4)) {
        *out_address = sdt_address;
        return true;
    }

    /* Otherwise scan entries: XSDT has 64-bit pointers, RSDT 32-bit. */
    uint64_t entry_count =
        ((uint64_t)header->length - sizeof(acpi_table_header_t)) /
        (acpi_signature_match(sdt_address, ACPI_SIG_XSDT, 4) ? 8u : 4u);
    if (entry_count == 0u) return false;

    const uint8_t *base = (const uint8_t *)sdt_address +
                          sizeof(acpi_table_header_t);

    for (uint64_t i = 0; i < entry_count; ++i) {
        void *entry_address = 0;
        if (acpi_signature_match(sdt_address, ACPI_SIG_XSDT, 4)) {
            uint64_t phys = 0;
            __builtin_memcpy(&phys, base + i * 8u, 8u);
            if (!acpi_map_phys(phys, KERNEL_PAGE_SIZE, &entry_address))
                continue;
        } else {
            uint32_t phys = 0;
            __builtin_memcpy(&phys, base + i * 4u, 4u);
            if (!acpi_map_phys(phys, KERNEL_PAGE_SIZE, &entry_address))
                continue;
        }

        if (acpi_table_validate(entry_address, KERNEL_PAGE_SIZE) &&
            acpi_signature_match(entry_address, signature, 4)) {
            *out_address = entry_address;
            return true;
        }
    }
    return false;
}

/* ---- MADT parsing ----------------------------------------------------- */

static bool acpi_parse_madt_entry(const uint8_t *entry, uint32_t remaining,
                                  acpi_info_t *info)
{
    if (entry == 0 || info == 0) return false;
    if (remaining < sizeof(acpi_madt_entry_t)) return false;

    const acpi_madt_entry_t *header = (const acpi_madt_entry_t *)entry;
    if (header->length == 0u || header->length > remaining) return false;

    switch (header->type) {
    case ACPI_MADT_TYPE_LOCAL_APIC: {
        if (header->length < sizeof(acpi_madt_local_apic_t)) return false;
        const acpi_madt_local_apic_t *lapic =
            (const acpi_madt_local_apic_t *)entry;
        /* Enabled bit (bit 0) indicates a usable CPU. We just record
         * the local APIC address from the MADT header instead. */
        (void)lapic;
        break;
    }
    case ACPI_MADT_TYPE_IO_APIC: {
        if (header->length < sizeof(acpi_madt_ioapic_t)) return false;
        const acpi_madt_ioapic_t *ioapic =
            (const acpi_madt_ioapic_t *)entry;
        if (info->ioapic_count < ACPI_MAX_IOAPICS) {
            acpi_ioapic_t *slot = &info->ioapics[info->ioapic_count++];
            slot->apic_id = ioapic->apic_id;
            slot->mmio_address = ioapic->address;
            slot->gsi_base = ioapic->global_system_interrupt_base;
            slot->present = true;
            log_info("ACPI: IOAPIC id=0x");
            kprint_hex(ioapic->apic_id);
            log_info(" mmio=0x");
            kprint_hex(ioapic->address);
            log_info(" gsi_base=");
            kprint_u64(ioapic->global_system_interrupt_base);
            serial_write("\n");
        }
        break;
    }
    case ACPI_MADT_TYPE_INTERRUPT_SOURCE_OVERRIDE: {
        if (header->length < sizeof(acpi_madt_iso_t)) return false;
        const acpi_madt_iso_t *iso = (const acpi_madt_iso_t *)entry;
        if (info->iso_override_count < ACPI_MAX_ISO_OVERRIDES) {
            acpi_iso_override_t *slot =
                &info->iso_overrides[info->iso_override_count++];
            slot->bus = iso->bus;
            slot->source = iso->source;
            slot->gsi = iso->global_system_interrupt;
            slot->flags = iso->flags;
            slot->present = true;
        }
        log_info("ACPI: ISO bus=0x");
        kprint_hex(iso->bus);
        log_info(" source=0x");
        kprint_hex(iso->source);
        log_info(" gsi=0x");
        kprint_hex(iso->global_system_interrupt);
        serial_write("\n");
        break;
    }
    default:
        /* Unknown record type: skip safely. */
        break;
    }
    return true;
}

static bool acpi_parse_madt(void *madt_address, acpi_info_t *info)
{
    if (madt_address == 0 || info == 0) return false;
    if (!acpi_table_validate(madt_address, KERNEL_PAGE_SIZE)) return false;

    const acpi_madt_t *madt = (const acpi_madt_t *)madt_address;
    if (madt->header.length < sizeof(acpi_madt_t)) return false;
    info->local_apic_address = madt->local_apic_address;

    const uint8_t *entries = (const uint8_t *)madt +
                             sizeof(acpi_madt_t);
    uint32_t entries_end =
        madt->header.length - sizeof(acpi_madt_t);
    uint32_t offset = 0;
    uint32_t guard = 0;

    while (offset + sizeof(acpi_madt_entry_t) <= entries_end && guard < 256u) {
        ++guard;
        const uint8_t *entry = entries + offset;
        const acpi_madt_entry_t *header = (const acpi_madt_entry_t *)entry;
        if (header->length == 0u) break; /* malformed: stop parsing */
        if (!acpi_parse_madt_entry(entry, entries_end - offset, info))
            break;
        offset += header->length;
        info->madt_entries++;
    }
    info->madt_found = true;
    return true;
}

/* ---- RSDP / XSDT / RSDT discovery ------------------------------------- */

bool acpi_find_table(const char *signature, void **out_address)
{
    if (signature == 0 || out_address == 0) return false;
    *out_address = 0;
    if (!acpi_info.valid || acpi_sdt_address == 0 || acpi_sdt_length == 0u)
        return false;
    /* Scan the SDT retained by acpi_init. Every candidate table is
     * checksum/length validated by acpi_find_in_sdt before its
     * signature is trusted. Tables larger than one page are not
     * validated (the scan passes KERNEL_PAGE_SIZE as the bound). */
    return acpi_find_in_sdt(acpi_sdt_address, acpi_sdt_length, signature,
                            out_address);
}

bool acpi_init(void)
{
    acpi_info.valid = false;
    acpi_info.rsdp_found = false;
    acpi_info.xsdt_used = false;
    acpi_info.madt_found = false;
    acpi_info.madt_entries = 0;
    acpi_info.ioapic_count = 0;
    acpi_info.iso_override_count = 0;
    for (uint32_t i = 0; i < ACPI_MAX_ISO_OVERRIDES; ++i) {
        acpi_info.iso_overrides[i].present = false;
    }
    acpi_info.local_apic_address = 0;
    acpi_sdt_address = 0;
    acpi_sdt_length = 0u;

    struct limine_rsdp_response *rsdp_response =
        limine_rsdp_request.response;
    if (rsdp_response == 0 || rsdp_response->address == 0) {
        log_warn("ACPI: no RSDP response from bootloader");
        return false;
    }

    uint64_t rsdp_phys = (uint64_t)(uintptr_t)rsdp_response->address;
    void *rsdp_virt = 0;
    if (!acpi_map_phys(rsdp_phys, 4096u, &rsdp_virt)) {
        log_warn("ACPI: cannot map RSDP physical 0x");
        kprint_hex(rsdp_phys);
        serial_write("\n");
        return false;
    }

    if (!acpi_rsdp_validate((const acpi_rsdp_t *)rsdp_virt, 4096u)) {
        log_warn("ACPI: RSDP validation failed");
        return false;
    }
    acpi_info.rsdp_found = true;

    log_info("ACPI: RSDP rev=");
    kprint_u64(((const acpi_rsdp_t *)rsdp_virt)->revision);
    serial_write(" phys=0x");
    kprint_hex(rsdp_phys);
    serial_write("\n");

    void *sdt_address = 0;
    uint32_t sdt_length = 0;
    bool use_xsdt = false;

    if (((const acpi_rsdp_t *)rsdp_virt)->revision >= ACPI_REVISION_2 &&
        ((const acpi_rsdp_t *)rsdp_virt)->xsdt_address != 0u) {
        uint64_t xsdt_phys = ((const acpi_rsdp_t *)rsdp_virt)->xsdt_address;
        if (acpi_map_phys(xsdt_phys, KERNEL_PAGE_SIZE, &sdt_address)) {
            sdt_length = KERNEL_PAGE_SIZE;
            use_xsdt = true;
            acpi_info.xsdt_used = true;
        }
    }

    if (!use_xsdt && ((const acpi_rsdp_t *)rsdp_virt)->rsdt_address != 0u) {
        uint32_t rsdt_phys = ((const acpi_rsdp_t *)rsdp_virt)->rsdt_address;
        if (acpi_map_phys(rsdt_phys, KERNEL_PAGE_SIZE, &sdt_address)) {
            sdt_length = KERNEL_PAGE_SIZE;
            use_xsdt = false;
        }
    }

    if (sdt_address == 0) {
        log_warn("ACPI: no XSDT/RSDT available");
        return false;
    }

    /* Validate the SDT header to get its real length. */
    if (!acpi_table_validate(sdt_address, sdt_length)) {
        log_warn("ACPI: SDT header validation failed");
        return false;
    }
    sdt_length = ((const acpi_table_header_t *)sdt_address)->length;
    acpi_sdt_address = sdt_address;
    acpi_sdt_length = sdt_length;

    /* Locate and parse MADT. */
    void *madt_address = 0;
    if (!acpi_find_in_sdt(sdt_address, sdt_length, ACPI_SIG_MADT,
                          &madt_address)) {
        log_warn("ACPI: MADT table not found");
        return false;
    }
    if (!acpi_parse_madt(madt_address, &acpi_info)) {
        log_warn("ACPI: MADT parsing failed");
        return false;
    }

    acpi_info.valid = true;
    log_info("ACPI: initialized (madt_entries=");
    kprint_u64(acpi_info.madt_entries);
    log_info(", ioapics=");
    kprint_u64(acpi_info.ioapic_count);
    serial_write(")\n");
    return true;
}

const acpi_info_t *acpi_info_get(void)
{
    return acpi_info.valid ? &acpi_info : 0;
}

uint32_t acpi_ioapic_mmio_address(uint32_t index)
{
    if (index >= acpi_info.ioapic_count) return 0u;
    return acpi_info.ioapics[index].mmio_address;
}

uint32_t acpi_ioapic_count(void)
{
    return acpi_info.ioapic_count;
}

bool acpi_iso_override_lookup(uint8_t bus, uint8_t source,
                              acpi_iso_override_t *out_override)
{
    if (!acpi_info.valid || out_override == 0) return false;
    for (uint32_t i = 0; i < acpi_info.iso_override_count; ++i) {
        const acpi_iso_override_t *iso = &acpi_info.iso_overrides[i];
        if (iso->present && iso->bus == bus && iso->source == source) {
            __builtin_memcpy(out_override, iso, sizeof(*out_override));
            return true;
        }
    }
    return false;
}

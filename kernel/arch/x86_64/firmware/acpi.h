#ifndef RADISHOS_X86_64_FIRMWARE_ACPI_H
#define RADISHOS_X86_64_FIRMWARE_ACPI_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "arch/x86_64/cpu/io.h"
#include <kernel/types.h>
#include <kernel/limits.h>

/* ACPI table signatures. */
#define ACPI_SIG_RSDP "RSD PTR "
#define ACPI_SIG_XSDT "XSDT"
#define ACPI_SIG_RSDT "RSDT"
#define ACPI_SIG_MADT "APIC"

/* ACPI revision constants. */
#define ACPI_REVISION_1 1u
#define ACPI_REVISION_2 2u

/* MADT structure types. */
#define ACPI_MADT_TYPE_LOCAL_APIC 0u
#define ACPI_MADT_TYPE_IO_APIC 1u
#define ACPI_MADT_TYPE_INTERRUPT_SOURCE_OVERRIDE 2u
#define ACPI_MADT_TYPE_LOCAL_APIC_NMI 4u

/* Maximum number of IOAPIC instances and MADT entries tracked. */
#define ACPI_MAX_IOAPICS 8u
#define ACPI_MAX_MADT_ENTRIES 64u
#define ACPI_MAX_ISO_OVERRIDES 16u

/* RSDP 2.0+ descriptor (XSDT-aware). */
typedef struct acpi_rsdp {
    char signature[8];            /* "RSD PTR " */
    uint8_t checksum;
    char oem_id[6];
    uint8_t revision;
    uint32_t rsdt_address;        /* RSDT physical address (1.0) */
    uint32_t length;              /* 2.0+: total length of this table */
    uint64_t xsdt_address;        /* 2.0+: XSDT physical address */
    uint8_t extended_checksum;
    uint8_t reserved[3];
} __attribute__((packed)) acpi_rsdp_t;

/* Generic ACPI table header. */
typedef struct acpi_table_header {
    char signature[4];
    uint32_t length;
    uint8_t revision;
    uint8_t checksum;
    char oem_id[6];
    char oem_table_id[8];
    uint32_t oem_revision;
    uint32_t creator_id;
    uint32_t creator_revision;
} __attribute__((packed)) acpi_table_header_t;

/* MADT header (local APIC address + flags). */
typedef struct acpi_madt {
    acpi_table_header_t header;
    uint32_t local_apic_address;
    uint32_t flags;
} __attribute__((packed)) acpi_madt_t;

/* Generic MADT entry header. */
typedef struct acpi_madt_entry {
    uint8_t type;
    uint8_t length;
} __attribute__((packed)) acpi_madt_entry_t;

/* MADT local APIC entry. */
typedef struct acpi_madt_local_apic {
    acpi_madt_entry_t entry;
    uint8_t acpi_processor_id;
    uint8_t apic_id;
    uint32_t flags;
} __attribute__((packed)) acpi_madt_local_apic_t;

/* MADT I/O APIC entry. */
typedef struct acpi_madt_ioapic {
    acpi_madt_entry_t entry;
    uint8_t apic_id;              /* I/O APIC ID */
    uint8_t reserved;
    uint32_t address;             /* MMIO physical address */
    uint32_t global_system_interrupt_base;
} __attribute__((packed)) acpi_madt_ioapic_t;

/* MADT interrupt source override entry. */
typedef struct acpi_madt_iso {
    acpi_madt_entry_t entry;
    uint8_t bus;
    uint8_t source;
    uint32_t global_system_interrupt;
    uint16_t flags;
} __attribute__((packed)) acpi_madt_iso_t;

/* Tracked I/O APIC instance discovered from ACPI MADT. */
typedef struct acpi_ioapic {
    uint8_t apic_id;
    uint32_t mmio_address;
    uint32_t gsi_base;
    bool present;
} acpi_ioapic_t;

typedef struct acpi_iso_override {
    uint8_t bus;
    uint8_t source;
    uint32_t gsi;
    uint16_t flags;
    bool present;
} acpi_iso_override_t;

/* Discovered ACPI information. */
typedef struct acpi_info {
    bool valid;
    bool rsdp_found;
    bool xsdt_used;
    bool madt_found;
    uint32_t madt_entries;
    acpi_ioapic_t ioapics[ACPI_MAX_IOAPICS];
    uint32_t ioapic_count;
    acpi_iso_override_t iso_overrides[ACPI_MAX_ISO_OVERRIDES];
    uint32_t iso_override_count;
    uint32_t local_apic_address;
} acpi_info_t;

/* Validare una tabella ACPI: firma, lunghezza e checksum byte per byte.
 * `address` è l'indirizzo virtuale HHDM della tabella; `length` è il
 * numero di byte da validare (deve essere >= sizeof(header)). */
bool acpi_table_validate(const void *address, uint32_t length);

/* Trovare una tabella ACPI per firma nello XSDT/RSDT.
 * Restituisce true e imposta *out_address se trovata e valida. */
bool acpi_find_table(const char *signature, void **out_address);

/* Inizializzare il sottosistema ACPI dalla risposta Limine RSDP.
 * Deve essere chiamato dopo boot_info_init() e HHDM. */
bool acpi_init(void);

/* Restituire le informazioni ACPI scoperte (solo dopo acpi_init()). */
const acpi_info_t *acpi_info_get(void);

/* Restituire l'indirizzo MMIO della prima I/O APIC trovata (o 0). */
uint32_t acpi_ioapic_mmio_address(uint32_t index);

/* Numero di I/O APIC scoperte. */
uint32_t acpi_ioapic_count(void);

/* Resolve a MADT Interrupt Source Override for a legacy ISA source.
 * Bus 0 is the legacy PCI/ISA interrupt domain used by QEMU. Returns
 * false when no override is present. */
bool acpi_iso_override_lookup(uint8_t bus, uint8_t source,
                              acpi_iso_override_t *out_override);

#endif /* RADISHOS_X86_64_FIRMWARE_ACPI_H */

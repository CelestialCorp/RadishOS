#ifndef RADISHOS_X86_64_INTERRUPT_IOAPIC_H
#define RADISHOS_X86_64_INTERRUPT_IOAPIC_H

#include <stdbool.h>
#include <stdint.h>
#include "arch/x86_64/cpu/io.h"
#include "arch/x86_64/firmware/acpi.h"
#include <kernel/types.h>
#include <kernel/limits.h>

/* Numero massimo di linee IRQ gestite dall'I/O APIC (ISA 0-15 + PCI). */
#define IOAPIC_MAX_IRQS 24u

/* Offset del registro di selezione e della finestra dati (accesso
 * indiretto, xAPIC mode). */
#define IOAPIC_REG_SELECT 0x00u
#define IOAPIC_REG_WINDOW 0x10u

/* Indici dei registri della redirection table (entry i: low=1+2*i,
 * high=2+2*i). */
#define IOAPIC_REG_ID 0x00u
#define IOAPIC_REG_VERSION 0x01u
#define IOAPIC_REDIRECT_BASE 0x01u

/* Campi del basso dword della redirection entry. */
#define IOAPIC_RTEL_VECTOR_MASK 0xffu
#define IOAPIC_RTEL_VECTOR_SHIFT 0u
#define IOAPIC_RTEL_DELIVERY_MODE_SHIFT 8u
#define IOAPIC_RTEL_DEST_MODE_SHIFT 11u
#define IOAPIC_RTEL_PIN_POLARITY_SHIFT 13u
#define IOAPIC_RTEL_MASK_SHIFT 16u

/* Campi dell'alto dword. */
#define IOAPIC_RTEH_DEST_SHIFT 56u

/* Modalità di consegna. */
#define IOAPIC_DELIVERY_FIXED 0u
#define IOAPIC_DELIVERY_LOWEST_PRIORITY 1u
#define IOAPIC_DELIVERY_SMI 2u
#define IOAPIC_DELIVERY_NMI 4u
#define IOAPIC_DELIVERY_INIT 5u
#define IOAPIC_REDIRECT_EXTINT 7u;

/* Stato di una linea IRQ. */
typedef enum {
    IOAPIC_IRQ_DISABLED = 0,
    IOAPIC_IRQ_ENABLED = 1,
    IOAPIC_IRQ_MASKED = 2,
} ioapic_irq_state_t;

/* Descrittore di una linea IRQ gestita dall'I/O APIC. */
typedef struct ioapic_irq {
    uint32_t gsi;                 /* Global System Interrupt */
    uint32_t vector;              /* IDT vector (0-255) */
    ioapic_irq_state_t state;
    bool enabled;
    bool masked;
    uint8_t apic_id;              /* Destinazione (Local APIC ID) */
} ioapic_irq_t;

/* Inizializzare l'I/O APIC dalle informazioni ACPI scoperte.
 * Restituisce false se nessuna I/O APIC e' trovata (stato valido). */
bool ioapic_init(void);

/* Restituire true se almeno un'istanza I/O APIC e' presente. */
bool ioapic_present(void);

/* Mascherare una linea IRQ (disabilita la consegna senza cambiare il
 * vettore configurato). Restituisce false se la linea e' inesistente. */
bool ioapic_mask_irq(uint32_t irq);

/* Smascherare una linea IRQ (abilita la consegna se abilitato). */
bool ioapic_unmask_irq(uint32_t irq);

/* Configurare una redirection entry: vettore, modalità, destinazione.
 * `masked` imposta il bit di mask iniziale. */
bool ioapic_configure_irq(uint32_t irq, uint32_t vector, uint8_t apic_id,
                          bool masked);

/* Inviare l'EOI per una linea IRQ (gestito tramite Local APIC EOI). */
void ioapic_eoi(uint32_t irq);

/* Restituire lo stato attuale di una linea IRQ. */
bool ioapic_irq_state(uint32_t irq, ioapic_irq_state_t *out_state);

/* Diagnostica: stampare lo stato delle redirection entry. */
void ioapic_dump_state(void);

#endif /* RADISHOS_X86_64_INTERRUPT_IOAPIC_H */

# ADR 0004 — Modello di sicurezza capability-based

- **Stato:** Proposed.
- **Milestone:** M0 (principio da valutare); M5+ (meccanismi).
- **Autorità:** proposta, non approvazione di un'implementazione.

## Contesto

Il progetto valuta un modello di autorizzazione esplicito per l'accesso a risorse, servizi e dispositivi. La separazione di processi o API non costituisce da sola isolamento.

## Proposta

Valutare un modello capability-based nel quale l'autorità deriva da handle/oggetti esplicitamente concessi, con diritti limitati e verificati dal kernel. Le capability non devono essere presentate come protezione DMA hardware.

## Questioni aperte

- Tipi di oggetti e diritti.
- Delega, derivazione, revoca e trasferimento.
- Confini tra capability, IPC e syscall ABI.
- Modello di minaccia e proprietà verificabili.
- Requisiti IOMMU per dispositivi DMA in M5.

## Conseguenze

Non implementare né dichiarare un sistema capability completo prima di un ADR approvato e di test che dimostrino l'enforcement.

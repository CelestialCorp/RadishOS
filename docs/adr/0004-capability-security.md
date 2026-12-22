# ADR 0004 — Modello di sicurezza capability-based

- **Stato:** Deferred fino alla progettazione sicurezza M5.
- **Milestone:** M0 (principio da valutare); M5+ (meccanismi).
- **Autorità:** proposta, non approvazione di un'implementazione.

## Contesto

Il progetto valuta un modello di autorizzazione esplicito per l'accesso a risorse, servizi e dispositivi. La separazione di processi o API non costituisce da sola isolamento.

## Decisione

Il modello capability-based è rinviato alla progettazione di sicurezza e user-space M5. Fino a quel momento non esiste un contratto di capability approvato. Le capability, se adottate, non devono essere presentate come protezione DMA hardware.

## Questioni aperte

- Tipi di oggetti e diritti.
- Delega, derivazione, revoca e trasferimento.
- Confini tra capability, IPC e syscall ABI.
- Modello di minaccia e proprietà verificabili.
- Requisiti IOMMU per dispositivi DMA in M5.

## Conseguenze

Non implementare né dichiarare un sistema capability completo prima di un ADR approvato e di test che dimostrino l'enforcement. Riaprire prima di M5, quando verranno definiti IPC, syscall ABI e accesso ai dispositivi.

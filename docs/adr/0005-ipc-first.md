# ADR 0005 — IPC-first

- **Stato:** Proposed.
- **Milestone:** M0 (direzione da valutare); M5+ (implementazione).
- **Autorità:** proposta, non approvazione di un protocollo.

## Contesto

La roadmap prevede servizi e componenti potenzialmente separati dal kernel. La comunicazione tra componenti richiederà interfacce esplicite.

## Proposta

Valutare IPC come interfaccia primaria tra servizi isolati, mantenendo trasporto, sincronizzazione e fast path come decisioni separate.

## Questioni aperte

- IPC sincrono, asincrono o combinato.
- Semantica di endpoint, canali, code e notifiche.
- Trasferimento di handle/capability e memoria condivisa.
- Gestione di backpressure, timeout, cancellazione e crash del peer.
- Requisiti prestazionali misurabili.

## Conseguenze

Non introdurre API IPC definitive prima della progettazione M5. Non assumere che IPC-first implichi automaticamente un microkernel.

# ADR 0005 — IPC-first

- **Stato:** Deferred fino alla progettazione user-space M5.
- **Milestone:** M0 (direzione da valutare); M5+ (implementazione).
- **Autorità:** proposta, non approvazione di un protocollo.

## Contesto

La roadmap prevede servizi e componenti potenzialmente separati dal kernel. La comunicazione tra componenti richiederà interfacce esplicite.

## Decisione

La scelta di un modello IPC-first e la definizione del protocollo sono rinviate alla progettazione user-space M5. La roadmap può mantenere IPC come direzione da valutare, ma non esiste ancora un'API approvata.

## Questioni aperte

- IPC sincrono, asincrono o combinato.
- Semantica di endpoint, canali, code e notifiche.
- Trasferimento di handle/capability e memoria condivisa.
- Gestione di backpressure, timeout, cancellazione e crash del peer.
- Requisiti prestazionali misurabili.

## Conseguenze

Non introdurre API IPC definitive prima della progettazione M5. Non assumere che IPC-first implichi automaticamente un microkernel. Riaprire insieme agli ADR 0003 e 0004 prima di M5.

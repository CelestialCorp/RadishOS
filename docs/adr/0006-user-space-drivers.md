# ADR 0006 — Collocazione dei driver

- **Stato:** Deferred.
- **Data:** 2026-12-21
- **Autorità:** rinvio esplicito approvato dal fondatore.
- **Milestone:** rivalutazione prima che M5 renda definitive le API dei driver.

## Contesto

RadishOS prevede servizi e driver potenzialmente isolati in user space, ma la scelta tra driver in kernel space e user space ha conseguenze su IPC, capability, IRQ, MMIO, DMA, bootstrap, affidabilità e complessità del kernel.

La matrice `docs/spec/device-ownership.md` definisce responsabilità e proprietà di sicurezza senza decidere dove debba essere eseguito il codice driver.

## Decisione

La scelta architetturale tra driver kernel-space e user-space è **rinviata a una valutazione dedicata**.

Questo ADR registra il rinvio, non una preferenza implicita per driver user-space, non una decisione ibrida e non l'approvazione di un framework.

## Conseguenze

- I driver bootstrap minimi necessari a M1 possono essere implementati senza fissare l'architettura generale dei driver futuri.
- Nessuna API pubblica di driver, modello definitivo di IPC o contratto di capability deve essere derivato da questa decisione.
- IRQ, MMIO e DMA restano risorse soggette a ownership esplicita; non si presume isolamento hardware DMA senza IOMMU attiva.
- Prima di M5 va prodotto un confronto documentato che includa almeno: isolamento, latenza, complessità, recovery, gestione IRQ/MMIO/DMA, bootstrap e testabilità.
- La decisione finale richiede un ADR successivo o una revisione esplicita di questo ADR.

## Alternative da valutare in seguito

1. Driver prevalentemente in kernel space.
2. Driver prevalentemente in user space con mediazione del kernel.
3. Modello ibrido con eccezioni bootstrap motivate.

Nessuna alternativa è selezionata in questo ADR.

## Criterio di riapertura

Riaprire la decisione prima di definire API irreversibili per driver user-space, capability di dispositivo o DMA in M5.

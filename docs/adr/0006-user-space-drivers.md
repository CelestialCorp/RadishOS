# ADR 0006 — Collocazione dei driver

- **Stato:** Accepted (solo percorso bootstrap M5); collocazione generale dei driver Deferred.
- **Data:** 2026-12-23
- **Autorità:** approvato dal fondatore per il perimetro ristretto descritto.

## Contesto
La collocazione dei driver influenza IPC, capability, IRQ, MMIO, DMA, bootstrap e recovery. M5 richiede un primo percorso VirtIO Block, non un framework universale.

## Decisione
Per M5:
- Il solo percorso driver necessario al bootstrap VirtIO Block può essere eseguito in kernel space come codice trusted.
- Il kernel mantiene ownership di IRQ, MMIO/PIO, allocazione DMA e completamenti; nessun processo user-space riceve accesso arbitrario a registri o buffer DMA.
- Capability e contratti interni limitano le operazioni, ma non costituiscono isolamento del dispositivo.
- Senza IOMMU attiva e verificata, il dispositivo è trusted per il test QEMU e DMA è limitato a buffer kernel dedicati; non si dichiara protezione hardware contro un dispositivo malevolo.
- Framework generale e collocazione dei driver futuri restano Deferred.

## Alternative considerate
Driver user-space immediati sono rinviati perché manca mediazione IRQ/MMIO/DMA. Framework universale kernel-space è fuori scope. Driver bootstrap kernel-space ristretto è scelto per un percorso testabile senza promettere isolamento non implementato.

## Conseguenze
Non abilitare bus mastering prima della validazione DMA. Ogni buffer ha ownership, direzione, allineamento, dimensione e lifetime espliciti. Nessun buffer DMA è mappato direttamente in user space. La collocazione generale va riaperta prima di un framework completo.

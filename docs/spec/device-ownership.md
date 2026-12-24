# Ownership dei dispositivi — modello M5

**Stato:** contratto M5 approvato da ADR 0006 e implementato per il solo percorso bootstrap VirtIO Block. Il driver resta kernel-space; DMA usa buffer kernel dedicati; user space riceve solo capability device QUERY. La collocazione generale dei driver e il framework universale restano Deferred. Nessuna IOMMU è configurata o rivendicata.

## Proprietà distinte

1. **Robustezza:** il kernel valida richieste, descrittori e limiti.
2. **Confinamento logico:** capability e handle limitano le operazioni esposte ai processi.
3. **Isolamento DMA hardware:** richiede una IOMMU attiva e verificata; non è implementato in M5.

Le prime due proprietà non dimostrano la terza.

## Matrice M5

| Risorsa | Owner M5 | Accesso user-space | Limiti |
| --- | --- | --- | --- |
| UART bootstrap | Kernel | Nessuno tramite capability M5 | Diagnostica seriale kernel. |
| Framebuffer bootstrap | Kernel | Nessuna nuova API M5 | Il percorso M1 resta invariato. |
| PCI configuration | Kernel | Nessun accesso diretto | Enumerazione PCI kernel-space. |
| VirtIO Block modern PCI | Driver bootstrap kernel-space | Solo metadati via `RADISH_OBJECT_DEVICE` + `RADISH_RIGHT_QUERY` | Nessun MMIO, IRQ o DMA esposto. VirtIO legacy non supportato. |
| DMA buffer/ring | Kernel/driver, con ownership temporanea device durante submit | Nessun mapping user-space | Buffer dedicati, dimensione/allineamento/direzione/lifetime validati; niente IOMMU. |
| IRQ | Kernel | Nessuna capability IRQ | Il driver M5 usa polling; nessun IRQ routing per VirtIO. |
| MMIO | Kernel | Nessuna capability MMIO | BAR mappato supervisor-only dal kernel. |

## Contratto DMA

- Ogni buffer ha proprietario, direzione, dimensione, allineamento, contiguità fisica, mapping, stato in-flight e ciclo di vita.
- Submit doppio, completion duplicata, free in-flight, dimensioni non valide e direzioni incompatibili sono rifiutati.
- Il bus mastering viene abilitato solo dopo allocazione/validazione del percorso DMA e configurazione delle queue.
- In assenza di IOMMU il dispositivo QEMU del test è trusted. Non si dichiara protezione hardware contro un dispositivo malevolo.
- I processi user-space non forniscono indirizzi fisici arbitrari e non ricevono buffer DMA.

## Confini approvati e decisioni rinviate

ADR 0006 approva soltanto il driver VirtIO Block bootstrap kernel-space. Non approva un framework generale né impone che i driver futuri siano tutti kernel-space o user-space. Restano Deferred: registrazione e assegnazione IRQ ai driver, consegna IRQ a processi, capability MMIO, recovery/riavvio driver, isolamento IOMMU e collocazione generale dei driver. Questi temi richiedono un ADR prima dell'implementazione.

## Criteri M5

- [x] Proprietario logico del percorso VirtIO Block esplicito.
- [x] MMIO e configurazione PCI gestiti dal kernel.
- [x] Capability device limitata a QUERY e metadati.
- [x] Buffer DMA kernel dedicati con direzione, ownership e lifetime verificati.
- [x] Bus mastering abilitato dopo la validazione della configurazione DMA.
- [x] Nessuna pretesa di isolamento hardware DMA senza IOMMU.
- [x] Test QEMU con dispositivo, senza dispositivo, pattern di lettura e errori.
- [ ] Framework generale, IRQ driver e IOMMU: Deferred, fuori perimetro M5.
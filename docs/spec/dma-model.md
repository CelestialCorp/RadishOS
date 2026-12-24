# Modello DMA M5

**Stato:** contratto approvato; implementazione completata per il percorso bootstrap M5 (buffer kernel dedicati `kernel/drivers/dma/buffer.c`, driver VirtIO Block con bus mastering solo dopo validazione del percorso DMA, test `RADISHOS:M5:DMA:PASS`/`VIRTIO:PASS`). La verifica hardware di isolamento DMA/IOMMU resta assente e non è rivendicata.

## Distinzioni
- Robustezza: il kernel valida richieste e strutture.
- Confinamento logico: il kernel assegna risorse e buffer a un componente.
- Isolamento DMA hardware: una IOMMU attiva impedisce al dispositivo di accedere a memoria non autorizzata.

Le prime due proprietà non dimostrano la terza.

## Contratto buffer
Ogni buffer DMA ha proprietario, direzione (device-read, device-write o bidirezionale), lunghezza, allineamento, contiguità fisica, mapping, stato di ownership e ciclo di vita espliciti. Il buffer non viene liberato né riutilizzato finché il dispositivo non ha completato o annullato la richiesta in modo verificabile.

## M5 senza IOMMU
In assenza di IOMMU configurata e verificata:
- non si dichiara isolamento DMA hardware;
- il dispositivo QEMU del percorso bootstrap è considerato trusted;
- si usano esclusivamente buffer kernel dedicati, validati e di dimensione limitata;
- i buffer non sono mappati direttamente in user space;
- bus mastering è abilitato solo dopo che il percorso DMA è stato validato;
- processi user-space non possono fornire indirizzi fisici arbitrari al dispositivo.

## Test
Allineamento, dimensione, overflow, direzione, ownership, doppio submit, completion duplicata, uso dopo free, device absent e completion error. Un test QEMU non equivale a prova IOMMU.

# Driver bootstrap e capability iniziali

**Stato:** percorso M5 implementato per VirtIO Block modern PCI; altri driver restano fuori perimetro.

## Percorso VirtIO Block

1. Il kernel enumera PCI e cerca il vendor/device VirtIO Block modern (device ID 0x1042).
2. Il driver valida le capability common/notify/device e il BAR; capability su BAR multipli o fuori intervallo sono rifiutate.
3. Mappa la finestra MMIO supervisor-only e verifica le lunghezze dei registri.
4. Negozia `VIRTIO_F_VERSION_1`; VirtIO legacy (0x1001) è rilevato ma non supportato.
5. Alloca ring descriptor/available/used e request staging in buffer DMA kernel dedicati.
6. Programma le queue, verifica capacità e block size, quindi abilita bus mastering.
7. Le letture sono bounded e sincrone; il completamento è rilevato tramite polling, senza IRQ.

Le capability PCI VirtIO sono controllate per puntatori, lunghezza, BAR, allineamento e limiti del region; il notify offset è validato e usa una scrittura a 16 bit quando non è negoziata notification data. Una completion deve avere indice, descriptor ID e lunghezza attesi. Timeout o completion inattesa disabilitano ulteriori I/O e mantengono le pagine DMA pinned.

## Capability bootstrap

- Se il device è presente, init riceve una capability `RADISH_OBJECT_DEVICE` con solo `RADISH_RIGHT_QUERY`.
- `device_query` restituisce tipo, flags, block size e block count.
- Nessun accesso a BAR/MMIO, IRQ o indirizzi fisici DMA viene concesso a user space.
- Se il device è assente, init continua senza capability device; il test atteso è `RADISHOS:M5:VIRTIO:ABSENT`.

## Limiti

- Nessuna IOMMU; il dispositivo QEMU è trusted e DMA hardware isolation non è rivendicata.
- Solo VirtIO modern PCI, una queue e polling su single CPU.
- Nessun framework driver generale, IRQ routing, hotplug o recovery.
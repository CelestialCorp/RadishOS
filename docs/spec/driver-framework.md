# Framework driver — confine M5

**Stato:** framework generale Deferred. M5 implementa soltanto il percorso bootstrap VirtIO Block kernel-space approvato da ADR 0006; non introduce un'API universale di driver, discovery, lifecycle o recovery.

## Perimetro implementato

- Enumerazione PCI kernel-space ereditata da M4.
- Individuazione della funzione VirtIO Block modern PCI e delle capability vendor.
- Mapping MMIO supervisor-only e negoziazione della feature `VIRTIO_F_VERSION_1`.
- Configurazione di una virtqueue limitata, buffer DMA kernel dedicati e letture block sincrone tramite polling.
- Oggetto device capability che espone soltanto metadati `QUERY` a user space.

## Contratti

- Il kernel mantiene ownership di PCI config, BAR/MMIO, bus mastering, queue e completamenti.
- Il driver valida BAR/capability/range prima di accedere ai registri.
- Le richieste DMA usano buffer kernel con dimensione, allineamento, direzione e stato in-flight verificati.
- Nessuna capability M5 concede MMIO, IRQ o buffer DMA a un processo.

## Non implementato / Deferred

- Framework generale di registrazione e probing dei driver.
- Driver user-space, consegna/revoca IRQ, MMIO capability e hotplug.
- Recovery, restart, timeout policy generalizzata e gestione multi-device.
- IOMMU e isolamento DMA hardware.
- Driver ATA/AHCI/NVMe, input, USB, display e audio.

Questi punti non sono difetti M5: sono esplicitamente fuori perimetro. La loro implementazione richiede ADR e criteri di accettazione dedicati.
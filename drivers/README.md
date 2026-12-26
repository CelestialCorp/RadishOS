# drivers — Device Manager and driver framework (M6)

## Overview

La directory `drivers/` contiene il Device Manager e i componenti relativi
alla gestione dei dispositivi (M6). I driver del bootstrap M5 (VirtIO Block,
kernel-space) restano in `kernel/drivers/`.

## File

| File | Descrizione |
|------|-------------|
| `README.md` | Questo documento |

Il Device Manager è implementato come server user-space in
`userland/servers/devmgr/`:

- `devmgr.c` — server principale: enumerazione PCI, endpoint IPC, loop messaggi
- `device.c` — registry dei dispositivi, stati, bind/unbind driver
- `driver.c` — registrazione dei driver, lookup per tipo

## Architettura

Il Device Manager esegue in user space (Ring 3) come processo isolato.
Possiede il registry dei dispositivi e comunica con i driver tramite IPC.
Ogni operazione privilegiata (MMIO, IRQ, DMA) è mediata dal kernel tramite
capability validate.

Il kernel mantiene ownership di tutte le risorse hardware (PCI config,
BAR/MMIO, IRQ, DMA). I driver user-space non ricevono accesso diretto ai
registri o alla memoria DMA.

## Stati del dispositivo

| Stato | Descrizione |
|-------|-------------|
| NEW | Scoperto, non ancora valutato |
| PROBING | Probe del driver in corso |
| BOUND | Driver associato, operativo |
| ONLINE | Online e disponibile |
| OFFLINE | Disabilitato (es. errore) |
| FAILED | Errore irreversibile |
| REMOVING | Rimozione in corso |

## Limitazioni

- Nessun hotplug di dispositivi
- Nessun MSI/MSI-X
- Nessuna IOMMU / isolamento DMA hardware
- Nessun accesso MMIO/IRQ/DMA diretto a processi user-space non autorizzati
- Probe/binding con driver user-space non ancora implementati: il protocollo
  attuale copre registrazione dei driver (nome + tipi supportati) e lista dei
  dispositivi; un driver registrato non ha un endpoint utilizzabile a lungo
  termine (la reply capability è one-shot, ADR 0020) finché non viene
  definito un canale driver persistente. Vedi `userland/servers/devmgr/devmgr.h`.

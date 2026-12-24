# Modello di fiducia M5

**Stato:** definito per il perimetro M5; coerente con ADR 0003–0006 e con il modello DMA. Le assunzioni qui elencate delimitano le prove, non certificano i componenti esterni.

## Trusted computing base

| Componente | Fiducia M5 | Motivazione/limite |
| --- | --- | --- |
| Kernel RadishOS | Trusted | Applica MMU, syscall, uaccess, capability, IPC e ownership DMA. Un kernel compromesso annulla le garanzie. |
| Toolchain e build scripts | Trusted for build | Versioni ufficiali fissate e verifiche CI; non costituisce una supply-chain audit indipendente. |
| Limine | Trusted boot dependency | Fornisce boot info e modulo; i dati ricevuti sono comunque validati. |
| Firmware/OVMF e QEMU | Trusted test platform | Configurazione di test riproducibile; non certifica firmware o hardware fisico. |
| VirtIO Block QEMU | Trusted device in M5 | Nessuna IOMMU; accesso limitato a buffer DMA kernel dedicati. |
| Initrd e ELF | Untrusted input | Validati da parser uSTAR e loader ELF prima dell'uso. |
| Processi Ring 3 | Untrusted | Tutti gli argomenti, handle, messaggi e puntatori sono ostili fino alla verifica. |
| Dispositivi fisici reali | Not evaluated | Nessun test di isolamento DMA o certificazione hardware. |

## Assunzioni di sicurezza

1. Il codice kernel e la toolchain non sono compromessi.
2. Il bootloader consegna strutture leggibili, ma i valori e gli intervalli vengono comunque controllati.
3. La CPU implementa le primitive x86-64-v1 dichiarate; NX può non essere disponibile.
4. Il dispositivo VirtIO usato in QEMU è benigno; M5 non protegge da DMA arbitrario senza IOMMU.
5. Un processo user-space può inviare input arbitrario e tentare di usare handle invalidi, revocati o con diritti insufficienti.

## Cosa non è dimostrato

- Secure Boot, misurazione/attestazione, firma dell'initrd o catena crittografica di avvio.
- Resistenza a vulnerabilità del kernel, side-channel, fault hardware o firmware ostile.
- Isolamento DMA hardware o sicurezza di dispositivi PCI fisici.
- Isolamento multi-core: M5 è single-CPU.

## Revisione

Ogni ampliamento della TCB, accesso IRQ/MMIO user-space, driver isolato o uso DMA da processi richiede una revisione del modello di fiducia e un ADR aggiornato.
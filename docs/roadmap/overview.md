# RadishOS — Roadmap generale

## Scopo

RadishOS è un progetto sperimentale di sistema operativo inizialmente destinato a x86-64. Lo sviluppo procede per milestone verificabili; ogni milestone separa contratti, implementazione, prove e funzionalità fuori ambito.

## Stato sintetico



| Milestone | Obiettivo | Stato |

| --- | --- | --- |

| M0 — Fondazioni | Contratti architetturali, ADR, policy, toolchain e gate T1/T2. | COMPLETATA. |

| M1 — Boot | Build freestanding, Limine, kernel higher-half, seriale, BIOS/UEFI QEMU. | COMPLETATA nel perimetro documentato. |

| M2 — CPU e interrupt | CPU info, GDT/TSS/IDT, eccezioni, PIC, Local APIC e timer. | COMPLETATA nel perimetro documentato. |

| M3 — Memoria | PMM, VMM, paging, TLB, address space e heap. | COMPLETATA nel perimetro documentato. |

| M4 — Processi | Task/thread, scheduler, context switch, sincronizzazione, FPU e Slab. | COMPLETATA nel perimetro documentato. |

| M5 — User space | Ring 3, ELF64, syscall ABI, IPC/capability, initrd/init, DMA e VirtIO Block bootstrap. | Implementata; audit finale e nuove verifiche in corso. |

| M6+ — Servizi e sistema | Device manager, VFS, filesystem e servizi ulteriori. | FUTURA / fuori ambito M5. |



M5 non rivendica IOMMU/DMA hardware isolation, VirtIO legacy, IRQ per il driver bootstrap, SMP, framework generale driver, VFS o lifecycle completo dei servizi. La chiusura formale M5 richiede che tutte le correzioni dell'audit siano verificate sul branch head esatto.

## Regole di avanzamento

- Una milestone è chiusa solo quando i suoi criteri di uscita sono soddisfatti e le prove sono collegate al commit esatto.
- Un documento o una directory pianificata non dimostra implementazione.
- Le decisioni Accepted, Proposed e Deferred sono distinte nell'indice ADR.
- Le prove storiche non certificano commit successivi.
- Le funzionalità future non devono essere anticipate con stub che dichiarano capacità non implementate.

## Dipendenze e decisioni

- Il contratto iniziale x86-64/Limine/higher-half è definito negli ADR 0002, 0007 e 0008.
- La famiglia e il pin iniziale LLVM/Clang/LLD sono definiti in ADR 0013.
- T1/T2 sono gate M0; T3/T4 sono gate M1; T5 è gate M2 (ADR 0010).
- Il contratto CPU M2 è in [exception-model.md](../spec/exception-model.md) e nella [roadmap M2](m2-cpu-interrupts.md).
- Le scelte di memoria dinamica e page-table management generale appartengono a M3.
- La scelta del modello kernel, IPC e capability è rinviata alla progettazione user-space/sicurezza prima di M5 (ADR 0003–0005).
- La collocazione generale dei driver è rinviata a una valutazione dedicata prima di M5 (ADR 0006).
- Requisiti IOMMU/DMA devono essere definiti per M5; non si dichiara isolamento DMA prima di una IOMMU configurata e verificata.

## Fonti

- [Fondazioni M0](m0-foundation.md)
- [Boot M1](m1-boot.md)
- [CPU e interrupt M2](m2-cpu-interrupts.md)
- [Registro ADR](../adr/README.md)

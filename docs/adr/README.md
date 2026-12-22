# Architecture Decision Records (ADR)

## Scopo

Questo indice distingue gli ADR effettivamente presenti nel repository dai temi pianificati. Un report di agente, una proposta tecnica o una convergenza tra agenti non costituisce approvazione del fondatore.

## Vocabolario

- **Accepted:** decisione approvata dal fondatore o formalmente accettata con autorità esplicita.
- **Proposed:** proposta tecnica in attesa di approvazione.
- **Deferred:** decisione rinviata; il rinvio non equivale ad approvare una delle alternative.
- **Open:** domanda non ancora risolta.
- **Superseded:** decisione sostituita da un ADR successivo.

Non usare stati intermedi come "Accepted in principle": registrare come Accepted soltanto il perimetro effettivamente approvato e lasciare esplicitamente aperti i dettagli non decisi.

## ADR presenti

| ADR | File | Stato | Perimetro |
| --- | --- | --- | --- |
| 0001 | [0001-project-goals.md](0001-project-goals.md) | Accepted | Ambito iniziale x86-64 e sviluppo incrementale; casi d'uso futuri aperti. |
| 0002 | [0002-x86-64-platform.md](0002-x86-64-platform.md) | Accepted | Piattaforma iniziale x86-64; minimo CPU/feature bitmap da fissare in M1. |
| 0003 | [0003-kernel-architecture.md](0003-kernel-architecture.md) | Deferred | Stile monolitico/microkernel/ibrido rinviato alla progettazione user-space prima di M5. |
| 0004 | [0004-capability-security.md](0004-capability-security.md) | Deferred | Modello capability rinviato alla progettazione sicurezza M5. |
| 0005 | [0005-ipc-first.md](0005-ipc-first.md) | Deferred | Direzione IPC-first e protocollo rinviati alla progettazione user-space M5. |
| 0006 | [0006-user-space-drivers.md](0006-user-space-drivers.md) | Deferred | La scelta kernel-space/user-space è rinviata; nessuna alternativa selezionata. |
| 0007 | [0007-bootloader-limine.md](0007-bootloader-limine.md) | Accepted | Limine v12.12.0, base revision 6 e protocollo immutabile per il boot M1 iniziale. |
| 0008 | [0008-kernel-address-layout.md](0008-kernel-address-layout.md) | Accepted | ELF64 non rilocabile higher-half, base virtuale 0xffffffff80000000 per il primo kernel. |
| 0010 | [0010-test-harness.md](0010-test-harness.md) | Accepted | T1/T2 gate M0; T3/T4 gate M1; T5 gate M2. |
| 0011 | [0011-abi-versioning.md](0011-abi-versioning.md) | Deferred | Versionamento ABI concreta rinviato a M5. |
| 0012 | [0012-asm-syntax.md](0012-asm-syntax.md) | Accepted | Sintassi GAS/AT&T in file .S preprocessati da Clang per il bootstrap x86-64. |
| 0013 | [0013-toolchain.md](0013-toolchain.md) | Accepted | LLVM/Clang/LLD 23.1.8 pin ufficiale; pacchetti host e runner non immutabili. |
| 0014 | [0014-posix-portability-v0.md](0014-posix-portability-v0.md) | Accepted | Profilo di portabilità v0 guidato dalle applicazioni; nessuna conformità generale. |
| 0015 | [0015-review-process.md](0015-review-process.md) | Accepted | Tre esiti di review e protezione di main; configurazione osservata e limiti documentati. |
| 0016 | [0016-project-license.md](0016-project-license.md) | Accepted | BSD-2-Clause implementata; copyright CelestialCorp (2026). |
| 0017 | [0017-cpu-baseline.md](0017-cpu-baseline.md) | Accepted | Baseline minima x86-64-v1, paging a quattro livelli, NX facoltativo in M1 e modello QEMU qemu64. |\n| 0018 | [0018-memory-management.md](0018-memory-management.md) | Accepted | Contratto iniziale M3: PMM bitmap, HHDM, paging supervisor-only, VMM corrente, address space kernel-shared, page fault fatale e heap bootstrap. |

Gli ADR elencati sopra sono i file attualmente presenti. Il loro stato si applica soltanto al perimetro descritto in ciascun documento. Il tema 0009 (initrd uSTAR) resta pianificato per M5.

## Decisioni approvate dal fondatore

| CPU M1 | x86-64-v1, paging a quattro livelli, nessun uso FPU/SIMD nel kernel M1, NX facoltativo e QEMU `qemu64` (ADR 0017). | Non certifica hardware fisico; feature successive restano fuori da M1. |

| Tema | Decisione approvata | Limite |
| --- | --- | --- |
| Toolchain | LLVM/Clang + LLD, versione iniziale 23.1.8 fissata nell'ADR 0013. | Runner Ubuntu e repository apt non sono snapshot immutabili. |
| Driver | Rinviare la scelta kernel-space/user-space a una valutazione dedicata. | Nessuna collocazione definitiva dei driver è approvata. |
| IOMMU | Non blocca M0–M4; requisiti di sicurezza da definire per M5. | Non implica isolamento DMA prima dell'IOMMU. |
| POSIX | Profilo di portabilità v0 guidato dalle applicazioni. | Non è conformità POSIX generale. |
| Test | T1–T5 baseline; T1/T2 gate M0, T3/T4 gate M1, T5 gate M2. | T5 dipende da IDT/eccezioni in M2. |
| GitHub review | Tre esiti di review e protezione di main prima dello sviluppo condiviso. | ADR 0015 documenta i tre esiti e la configurazione corrente; status checks e approvazioni obbligatorie non sono attivi. |

## Temi ADR pianificati — non ancora formalizzati come ADR

| ID pianificato | Tema | Nota |
| --- | --- | --- |
| 0009 | Initrd uSTAR | Tema previsto per M5. |

## Regole di modifica

1. Non cambiare lo stato di un ADR sulla base del solo consenso degli agenti.
2. Ogni ADR creato deve contenere contesto, decisione, stato, conseguenze, alternative considerate e riferimenti.
3. Le decisioni approvate dall'utente devono mantenere esattamente il loro perimetro.
4. Le proposte tecniche devono restare marcate Proposed finché il fondatore non le approva.
5. I temi pianificati non sono ADR e non devono apparire come decisioni già registrate.
6. Le modifiche agli ADR sono additive e tracciabili; non riscrivere la cronologia per far apparire una proposta come decisione originaria.

# Architecture Decision Records (ADR)

## Scopo e vocabolario

Questo indice distingue le decisioni approvate dai temi ancora aperti. Un report tecnico o una proposta non costituisce approvazione del fondatore.

- **Accepted:** decisione approvata, limitatamente al perimetro descritto.
- **Proposed:** proposta in attesa di approvazione.
- **Deferred:** decisione rinviata; non equivale a scegliere un'alternativa.
- **Open:** domanda non risolta.
- **Superseded:** decisione sostituita da un ADR successivo.

## ADR presenti

| ADR | File | Stato | Perimetro |
| --- | --- | --- | --- |
| 0001 | [0001-project-goals.md](0001-project-goals.md) | Accepted | Ambito iniziale x86-64 e sviluppo incrementale. |
| 0002 | [0002-x86-64-platform.md](0002-x86-64-platform.md) | Accepted | Piattaforma iniziale x86-64. |
| 0003 | [0003-kernel-architecture.md](0003-kernel-architecture.md) | Accepted (M5) | Architettura ibrida; enforcement nel kernel e processi isolati in user space. |
| 0004 | [0004-capability-security.md](0004-capability-security.md) | Accepted (base M5) | Capability tipizzate, handle locali, diritti riducibili e revoca derivata. |
| 0005 | [0005-ipc-first.md](0005-ipc-first.md) | Accepted (base M5) | Endpoint sincroni, messaggi e code bounded, backpressure e wait queue. |
| 0006 | [0006-user-space-drivers.md](0006-user-space-drivers.md) | Accepted (bootstrap M5); Deferred (generale) | VirtIO Block bootstrap kernel-space; collocazione generale driver aperta. |
| 0007 | [0007-bootloader-limine.md](0007-bootloader-limine.md) | Accepted | Limine v12.12.0, base revision 6 e protocollo boot M1. |
| 0008 | [0008-kernel-address-layout.md](0008-kernel-address-layout.md) | Accepted | ELF64 higher-half non rilocabile, base 0xffffffff80000000. |
| 0009 | [0009-initrd-ustar.md](0009-initrd-ustar.md) | Accepted (contratto M5) | uSTAR non compresso, read-only e parser ristretto. |
| 0010 | [0010-test-harness.md](0010-test-harness.md) | Accepted | Gate T1/T2 M0, T3/T4 M1 e T5 M2. |
| 0011 | [0011-abi-versioning.md](0011-abi-versioning.md) | Accepted (ABI v1 M5) | ABI x86-64 versionata e convenzione syscall. |
| 0012 | [0012-asm-syntax.md](0012-asm-syntax.md) | Accepted | Sintassi GAS/AT&T. |
| 0013 | [0013-toolchain.md](0013-toolchain.md) | Accepted | LLVM/Clang/LLD 23.1.8. |
| 0014 | [0014-posix-portability-v0.md](0014-posix-portability-v0.md) | Accepted | Profilo di portabilità v0 guidato dalle applicazioni. |
| 0015 | [0015-review-process.md](0015-review-process.md) | Accepted | Processo review e protezione di main. |
| 0016 | [0016-project-license.md](0016-project-license.md) | Accepted | BSD-2-Clause e copyright CelestialCorp. |
| 0017 | [0017-cpu-baseline.md](0017-cpu-baseline.md) | Accepted | Baseline x86-64-v1, paging a quattro livelli, NX facoltativo e QEMU qemu64. |
| 0018 | [0018-memory-management.md](0018-memory-management.md) | Accepted | Contratto iniziale M3 per PMM, paging, VMM e address space. |
| 0019 | [0019-m6-services-architecture.md](0019-m6-services-architecture.md) | Accepted (perimetro M6) | Device manager, VFS, tmpfs, supervisor, shell; estensione capability e ABI. |
| 0020 | [0020-ipc-sender-identity-and-reply.md](0020-ipc-sender-identity-and-reply.md) | Proposed | PID autenticato separato dalla capability SEND trasferita per la risposta; nessuna nuova syscall. |
| 0021 | [0021-process-manager-capability.md](0021-process-manager-capability.md) | Accepted (modello M6) | Authority kernel-owned PROCESS_MANAGER con diritto SPAWN; bootstrap e implementazione PROCESS_SPAWN differiti al blocco successivo. |

## Decisioni M5 approvate dal fondatore il 2026-12-23

| Tema | Decisione | Limite |
| --- | --- | --- |
| Architettura | Ibrida: meccanismi di enforcement nel kernel e processi Ring 3 isolati. | Non impone la collocazione user-space di tutti i driver. |
| Capability | Capability tipizzate, diritti espliciti, derivazione solo riduttiva e revoca discendente. | Confinamento logico, non isolamento DMA. |
| IPC | Endpoint sincroni con code limitate e messaggi versionati. | Shared memory e IPC asincrono generalizzato rinviati. |
| ABI | ABI nativa x86-64 v1, registri syscall e tipi fissi. | Nessuna compatibilità POSIX generale. |
| Driver | VirtIO Block bootstrap ristretto in kernel space. | Collocazione generale e framework driver restano Deferred. |
| Initrd | uSTAR read-only con validazione rigorosa. | Nessun filesystem scrivibile o persistente. |
| DMA | Buffer kernel dedicati e ownership esplicita. | Nessuna pretesa di isolamento hardware senza IOMMU attiva e verificata. |

## Decisioni approvate precedenti e limiti

- **CPU M1:** x86-64-v1, paging a quattro livelli, NX facoltativo e QEMU qemu64; non certifica hardware fisico (ADR 0017).
- **Toolchain:** LLVM/Clang + LLD 23.1.8; runner Ubuntu e repository apt non sono snapshot immutabili (ADR 0013).
- **POSIX:** profilo v0 guidato dalle applicazioni, non conformità generale (ADR 0014).
- **Test:** T1/T2 M0, T3/T4 M1, T5 M2 (ADR 0010).
- **GitHub review:** processo e configurazione descritti in ADR 0015; non implica status checks o approvazioni obbligatorie attive.

## Regole di modifica

1. Non cambiare lo stato di un ADR sulla base del solo consenso degli agenti.
2. Ogni ADR deve contenere contesto, decisione, stato, conseguenze e alternative considerate.
3. Le decisioni approvate dall'utente mantengono esattamente il perimetro approvato.
4. Le proposte tecniche restano Proposed finché non approvate.
5. Le modifiche agli ADR sono additive e tracciabili; non riscrivere la cronologia per far apparire una proposta come decisione originaria.

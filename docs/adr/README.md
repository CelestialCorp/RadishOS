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
| 0001 | [0001-project-goals.md](0001-project-goals.md) | Proposed | Obiettivi e non-obiettivi; da approvare. |
| 0002 | [0002-x86-64-platform.md](0002-x86-64-platform.md) | Proposed | x86-64 come piattaforma iniziale; baseline CPU ancora aperta. |
| 0003 | [0003-kernel-architecture.md](0003-kernel-architecture.md) | Open | Stile kernel monolitico/microkernel/ibrido non deciso. |
| 0004 | [0004-capability-security.md](0004-capability-security.md) | Proposed | Principio capability-based da valutare; enforcement M5+. |
| 0005 | [0005-ipc-first.md](0005-ipc-first.md) | Proposed | Direzione IPC-first da valutare; protocollo non deciso. |
| 0006 | [0006-user-space-drivers.md](0006-user-space-drivers.md) | Deferred | La scelta kernel-space/user-space è rinviata; nessuna alternativa selezionata. |
| 0007 | [0007-bootloader-limine.md](0007-bootloader-limine.md) | Proposed | Limine v12.12.0, base revision 6 e protocollo higher-half proposti per M1. |
| 0008 | [0008-kernel-address-layout.md](0008-kernel-address-layout.md) | Proposed | Layout higher-half non rilocabile proposto, non approvato. |
| 0010 | [0010-test-harness.md](0010-test-harness.md) | Proposed | Baseline T1–T5 approvata; dettagli harness e gate da finalizzare. |
| 0011 | [0011-abi-versioning.md](0011-abi-versioning.md) | Deferred | Versionamento ABI concreta rinviato a M5. |
| 0013 | [0013-toolchain.md](0013-toolchain.md) | Accepted | Famiglia LLVM/Clang + LLD; versioni e distribuzione ancora aperte. |
| 0014 | [0014-posix-portability-v0.md](0014-posix-portability-v0.md) | Accepted | Profilo di portabilità v0 guidato dalle applicazioni; nessuna conformità generale. |
| 0015 | [0015-review-process.md](0015-review-process.md) | Accepted | Tre esiti di review e protezione di main; configurazione osservata e limiti documentati. |
| 0016 | [0016-project-license.md](0016-project-license.md) | Accepted | BSD-2-Clause approvata; intestazione copyright e file LICENSE da completare. |

Gli ADR elencati sopra sono i file attualmente presenti. Il loro stato si applica soltanto al perimetro descritto in ciascun documento. I temi 0009 (initrd uSTAR) e 0012 (sintassi assembly) restano pianificati per milestone successive e non sono ADR M0 mancanti.

## Decisioni approvate dal fondatore

| Tema | Decisione approvata | Limite |
| --- | --- | --- |
| Toolchain | LLVM/Clang + LLD; versioni esatte da fissare. | Non è approvato un numero di versione o un digest. |
| Driver | Rinviare la scelta kernel-space/user-space a una valutazione dedicata. | Nessuna collocazione definitiva dei driver è approvata. |
| IOMMU | Non blocca M0–M4; requisiti di sicurezza da definire per M5. | Non implica isolamento DMA prima dell'IOMMU. |
| POSIX | Profilo di portabilità v0 guidato dalle applicazioni. | Non è conformità POSIX generale. |
| Test | T1–T5 sono la baseline della strategia M0/M1. | Gate e milestone devono essere specificati; T5 dipende da IDT/eccezioni in M2. |
| GitHub review | Tre esiti di review e protezione di main prima dello sviluppo condiviso. | ADR 0015 documenta i tre esiti e la configurazione corrente; status checks e approvazioni obbligatorie non sono attivi. |

## Temi ADR pianificati — non ancora formalizzati come ADR

| ID pianificato | Tema | Nota |
| --- | --- | --- |
| 0009 | Initrd uSTAR | Tema previsto per M5. |
| 0012 | Sintassi assembly NASM/GAS | Scelta prevista per M1.

## Regole di modifica

1. Non cambiare lo stato di un ADR sulla base del solo consenso degli agenti.
2. Ogni ADR creato deve contenere contesto, decisione, stato, conseguenze, alternative considerate e riferimenti.
3. Le decisioni approvate dall'utente devono mantenere esattamente il loro perimetro.
4. Le proposte tecniche devono restare marcate Proposed finché il fondatore non le approva.
5. I temi pianificati non sono ADR e non devono apparire come decisioni già registrate.
6. Le modifiche agli ADR sono additive e tracciabili; non riscrivere la cronologia per far apparire una proposta come decisione originaria.

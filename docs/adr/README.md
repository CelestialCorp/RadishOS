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
| 0006 | [0006-user-space-drivers.md](0006-user-space-drivers.md) | Deferred | Scelta kernel-space/user-space rinviata a valutazione dedicata. |
| 0013 | [0013-toolchain.md](0013-toolchain.md) | Accepted | Famiglia LLVM/Clang + LLD approvata; versioni e distribuzione aperte. |
| 0014 | [0014-posix-portability-v0.md](0014-posix-portability-v0.md) | Accepted | Profilo di portabilità v0 guidato dalle applicazioni; nessuna conformità generale. |
| 0015 | [0015-review-process.md](0015-review-process.md) | Accepted (perimetro limitato) | Tre esiti di review e protezione PR di main; configurazione effettiva documentata. |
| 0016 | [0016-project-license.md](0016-project-license.md) | Open | Licenza del progetto non ancora scelta; nessun riuso autorizzato per inferenza dalla visibilità pubblica. |

## Decisioni approvate dal fondatore

| Tema | Decisione approvata | Limite |
| --- | --- | --- |
| Toolchain | LLVM/Clang + LLD; versioni esatte da fissare. | Famiglia approvata; versione, digest e distribuzione aperti. |
| Driver | Rinviare la scelta kernel-space/user-space a una valutazione dedicata. | Nessuna collocazione definitiva approvata. |
| IOMMU | Non blocca M0–M4; requisiti di sicurezza da definire per M5. | Non implica isolamento DMA prima dell'IOMMU. |
| POSIX | Profilo di portabilità v0 guidato dalle applicazioni. | Non è conformità POSIX generale. |
| Test | T1–T5 sono la baseline della strategia M0/M1. | Gate e milestone specifici devono rispettare le dipendenze; T5 dipende da IDT/eccezioni in M2. |
| GitHub review | Tre esiti di review e protezione di `main` prima dello sviluppo condiviso. | La ruleset corrente richiede PR e thread risolti, ma zero approvazioni obbligatorie e nessuno status check. |

## Temi ADR pianificati — file non ancora creati

| ID pianificato | Tema | Nota |
| --- | --- | --- |
| 0001 | Obiettivi e non-obiettivi | Tema previsto dalla struttura M0. |
| 0002 | Piattaforma x86-64 | Tema previsto dalla struttura M0. |
| 0003 | Architettura kernel | Non scegliere monolitico/microkernel per inferenza. |
| 0004 | Sicurezza capability-based | Modello concettuale da validare. |
| 0005 | IPC-first | Motivazione e confini da formalizzare. |
| 0007 | Bootloader Limine | Revisione e commit della specifica da fissare. |
| 0008 | Layout indirizzi kernel | Proposta higher-half non rilocabile ancora da approvare. |
| 0009 | Initrd uSTAR | Tema previsto per M5. |
| 0010 | Harness test QEMU e host-side | La baseline T1–T5 è approvata; dettagli esecutivi ancora da formalizzare. |
| 0011 | Versionamento ABI | Tema previsto per M5. |
| 0012 | Sintassi assembly NASM/GAS | Scelta prevista per M1. |

## Regole di modifica

1. Non cambiare lo stato di un ADR sulla base del solo consenso degli agenti.
2. Ogni ADR creato deve contenere contesto, decisione, stato, conseguenze, alternative considerate e riferimenti.
3. Le decisioni approvate dall'utente devono mantenere esattamente il loro perimetro.
4. Le proposte tecniche devono restare marcate Proposed finché il fondatore non le approva.
5. I temi pianificati non sono ADR e non devono apparire come decisioni già registrate.
6. Le modifiche agli ADR sono additive e tracciabili; non riscrivere la cronologia per far apparire una proposta come decisione originaria.

# Architecture Decision Records (ADR)

## Scopo

Questo indice elenca le decisioni architetturali e il loro stato. Un report di agente, una proposta tecnica o una convergenza tra agenti non costituisce approvazione del fondatore.

## Vocabolario

- **Accepted:** decisione approvata dal fondatore o formalmente accettata con autorità esplicita.
- **Proposed:** proposta tecnica in attesa di approvazione.
- **Deferred:** decisione rinviata; il rinvio non equivale ad approvare una delle alternative.
- **Open:** domanda non ancora risolta.
- **Superseded:** decisione sostituita da un ADR successivo.

## Decisioni approvate dal fondatore

| Tema | Decisione approvata | Limite |
| --- | --- | --- |
| Toolchain | LLVM/Clang + LLD; versioni esatte da fissare. | La famiglia è approvata, ma non è ancora approvato un numero di versione o un digest. |
| Driver | Rinviare la scelta kernel-space/user-space a una valutazione dedicata. | Nessuna collocazione definitiva dei driver è approvata. |
| IOMMU | Non blocca M0–M4; requisiti di sicurezza da definire per M5. | Non implica isolamento DMA prima dell'IOMMU. |
| POSIX | Profilo di portabilità v0 guidato dalle applicazioni. | Non è conformità POSIX generale. |
| Test | T1–T5 sono la baseline della strategia M0/M1. | Gate, criteri e collocazione per milestone vanno specificati; T5 dipende da IDT/eccezioni in M2 secondo la roadmap corrente. |
| GitHub review | Tre esiti di review e protezione di `main` prima dello sviluppo condiviso. | I tre esiti e la configurazione concreta devono essere formalizzati; la protezione non è ancora verificata come attiva. |

## ADR previsti

| ADR | Tema | Stato corrente |
| --- | --- | --- |
| 0001 | Obiettivi e non-obiettivi | Proposed — da consolidare |
| 0002 | Piattaforma x86-64 | Proposed — da consolidare |
| 0003 | Architettura kernel | Open — non approvare una scelta monolitica/microkernel per inferenza |
| 0004 | Sicurezza capability-based | Proposed — modello concettuale da validare |
| 0005 | IPC-first | Proposed — motivazione e confini da formalizzare |
| 0006 | Driver user-space | Deferred — la scelta driver kernel/user-space è esplicitamente rinviata |
| 0007 | Bootloader Limine | Proposed — fissare revisione e commit della specifica |
| 0008 | Layout indirizzi kernel | Proposed — higher-half da validare e approvare |
| 0009 | Initrd uSTAR | Deferred — previsto per M5 |
| 0010 | Harness test QEMU e host-side | Accepted in principle — baseline T1–T5 approvata; dettagli esecutivi aperti |
| 0011 | Versionamento ABI | Deferred — dettagli ABI legati a M5 |
| 0012 | Sintassi assembly NASM/GAS | Open — previsto per M1 |
| 0013 | Toolchain LLVM/Clang + LLD | Accepted in principle — famiglia approvata; pinning esatto ancora aperto |

## Regole di modifica

1. Non cambiare lo stato di un ADR sulla base del solo consenso degli agenti.
2. Ogni ADR deve contenere contesto, decisione, stato, conseguenze, alternative considerate e riferimenti.
3. Le decisioni approvate dall'utente devono mantenere esattamente il loro perimetro.
4. Le proposte tecniche devono restare marcate Proposed finché il fondatore non le approva.
5. Le modifiche agli ADR sono additive e tracciabili; non riscrivere la cronologia per far apparire una proposta come decisione originaria.

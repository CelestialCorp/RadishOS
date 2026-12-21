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
| 0006 | [0006-user-space-drivers.md](0006-user-space-drivers.md) | Deferred | La scelta kernel-space/user-space è rinviata; nessuna alternativa selezionata. |
| 0013 | [0013-toolchain.md](0013-toolchain.md) | Accepted | Famiglia LLVM/Clang + LLD; versioni e distribuzione ancora aperte. |
| 0014 | [0014-posix-portability-v0.md](0014-posix-portability-v0.md) | Accepted | Profilo di portabilità v0 guidato dalle applicazioni; nessuna conformità generale. |
| 0015 | [0015-review-process.md](0015-review-process.md) | Accepted | Tre esiti di review e protezione di main; configurazione osservata e limiti documentati. |
| 0016 | [0016-project-license.md](0016-project-license.md) | Open | Licenza del repository non ancora scelta. |\n| 0007 | [0007-bootloader-limine.md](0007-bootloader-limine.md) | Proposed | Limine v12.12.0, base revision 6 e protocollo higher-half proposti per M1. |

Gli ADR elencati sopra sono i file attualmente presenti. Il loro stato si applica soltanto al perimetro descritto in ciascun documento.

## Decisioni approvate dal fondatore

| Tema | Decisione approvata | Limite |
| --- | --- | --- |
| Toolchain | LLVM/Clang + LLD; versioni esatte da fissare. | Non è approvato un numero di versione o un digest. |
| Driver | Rinviare la scelta kernel-space/user-space a una valutazione dedicata. | Nessuna collocazione definitiva dei driver è approvata. |
| IOMMU | Non blocca M0–M4; requisiti di sicurezza da definire per M5. | Non implica isolamento DMA prima dell'IOMMU. |
| POSIX | Profilo di portabilità v0 guidato dalle applicazioni. | Non è conformità POSIX generale. |
| Test | T1–T5 sono la baseline della strategia M0/M1. | Gate e milestone devono essere specificati; T5 dipende da IDT/eccezioni in M2. |
| GitHub review | Tre esiti di review e protezione di `main` prima dello sviluppo condiviso. | ADR 0015 documenta i tre esiti e la configurazione corrente; status checks e approvazioni obbligatorie non sono attivi. |

## Temi ADR pianificati — file non ancora creati

| ID pianificato | Tema | Nota |
| --- | --- | --- |
| 0001 | Obiettivi e non-obiettivi | Tema M0 ancora da formalizzare. |
| 0002 | Piattaforma x86-64 | Tema M0 ancora da formalizzare. |
| 0003 | Architettura kernel | Non scegliere monolitico/microkernel per inferenza. |
| 0004 | Sicurezza capability-based | Modello concettuale da validare; M5. |
| 0005 | IPC-first | Motivazione e confini da formalizzare. |
| 0007 | Bootloader Limine | Revisione e commit della specifica da fissare. |
| 0008 | Layout indirizzi kernel | Proposta higher-half non rilocabile ancora da approvare. |
| 0009 | Initrd uSTAR | Tema previsto per M5. |
| 0010 | Harness test QEMU e host-side | Baseline T1–T5 approvata; dettagli esecutivi da formalizzare. |
| 0011 | Versionamento ABI | Tema previsto per M5. |
| 0012 | Sintassi assembly NASM/GAS | Scelta prevista per M1. |

## Regole di modifica

1. Non cambiare lo stato di un ADR sulla base del solo consenso degli agenti.
2. Ogni ADR creato deve contenere contesto, decisione, stato, conseguenze, alternative considerate e riferimenti.
3. Le decisioni approvate dall'utente devono mantenere esattamente il loro perimetro.
4. Le proposte tecniche devono restare marcate Proposed finché il fondatore non le approva.
5. I temi pianificati non sono ADR e non devono apparire come decisioni già registrate.
6. Le modifiche agli ADR sono additive e tracciabili; non riscrivere la cronologia per far apparire una proposta come decisione originaria.

# x86-64 CPU Requirements — Initial Baseline

**Status:** baseline M1 approvata dal fondatore il 2026-12-22; vedere ADR 0017. La decisione fissa il contratto architetturale e il modello CPU CI, ma non certifica hardware fisico.

## Piattaforma e baseline proposta

La piattaforma iniziale è x86-64 (ADR 0002). Per M1 è adottata la baseline **x86-64-v1**:

- CPU x86-64 in long mode; PAE e MSR sono prerequisiti architetturali del long mode.
- Paging x86-64 a quattro livelli richiesto tramite Limine e verificato dal kernel.
- Generazione codice C con `-march=x86-64`; il kernel usa anche `-mgeneral-regs-only`.
- Nessuna istruzione FPU/SIMD è ammessa nel percorso early-kernel M1, verificata dal controllo ELF.
- Modello CPU normativo per i test QEMU: `qemu64`, esplicitato per BIOS e UEFI.
- NX non è dichiarato requisito minimo M1: il protocollo Limine lo abilita se disponibile. M1 non modifica le page table e non promette W^X hardware quando NX manca.
- APIC, timer, SMP, gestione FPU e feature CPU successive sono fuori dal perimetro M1.

Questa decisione completa il minimo CPU lasciato aperto da ADR 0002. Il perimetro vincolante è definito in ADR 0017.

## Contratto di boot e feature

Il kernel M1 dipende dalle garanzie dichiarate dal protocollo Limine fissato in ADR 0007:
- ingresso x86-64 in long mode;
- paging a quattro livelli richiesto e validato;
- ABI System V x86-64 senza FP/SIMD durante l'handoff;
- nessuna assunzione che IDT, TSS o interrupt siano già inizializzati;
- NX attivo solo se disponibile secondo la specifica;
- nessun uso di APIC, timer, SMP o FPU/SIMD in M1.

Il kernel non deve dedurre la disponibilità di una feature dal solo target triplet del compilatore. Ogni feature opzionale usata in milestone future deve essere verificata prima dell'uso, con un errore chiaro quando è obbligatoria e assente.

## Verifica e prove richieste

- Compilazione del kernel M1 con `-march=x86-64` e `-mgeneral-regs-only`.
- Verificatore ELF per architettura, entry, richieste Limine, segmenti e assenza di istruzioni FP/SIMD vietate.
- Test BIOS e UEFI con modello QEMU `qemu64`.
- Registrazione in CI di modello CPU, versione QEMU, versione OVMF, versioni host, exit code, marker seriali e hash degli artefatti.
- I test QEMU dimostrano il comportamento nel modello emulato, non certificano hardware fisico.
- Prima della chiusura M1, approvare formalmente la baseline e ottenere CI PASS sul commit finale.

## Politica NX

NX è una feature di protezione della memoria e non è un prerequisito dichiarato della baseline proposta per M1. Limine imposta NX se disponibile; senza NX il processore non può applicare la non-eseguibilità hardware alle pagine. M1 non gestisce direttamente le page table, quindi non deve presentare i flag ELF come prova di W^X hardware. La milestone che implementerà la gestione memoria dovrà definire se NX diventa obbligatorio e aggiungere il controllo CPUID appropriato.

## Politica FPU/SSE

Il protocollo Limine usa System V ABI x86-64 senza FP/SIMD al passaggio di controllo. M1 evita FPU/SIMD nel kernel e compila con `-mgeneral-regs-only`; il verificatore ELF controlla i binari prodotti. L'eventuale uso futuro richiederà una decisione sulla proprietà dello stato FPU/SIMD e sull'inizializzazione CPU in una milestone successiva.

## Decisione approvata

Il fondatore ha approvato x86-64-v1, QEMU `qemu64` e NX facoltativo per M1 il 2026-12-22. La policy di protezione hardware NX sarà valutata nella milestone memoria.

## Fonti normative

- ADR 0002 — piattaforma iniziale x86-64.
- ADR 0007 — protocollo Limine e revisione fissata.
- ADR 0017 — proposta CPU M1, stato Proposed.
- Limine Boot Protocol, commit immutabile `877c2d4c50e170575f8b8e7fbf7b8fa89b1dc157`, sezioni ABI x86-64, memory layout e machine state.

## Estensione M2 — rilevamento CPU e interrupt controller

M2 rileva tramite CPUID il vendor, il brand, family/model/stepping, le larghezze degli indirizzi e le feature MSR, APIC, x2APIC, TSC, PAT, NX, long mode e le feature FPU/SIMD come informazioni. Il kernel richiede MSR, APIC e long mode prima di inizializzare le strutture M2; non abilita né usa FPU/SIMD.

Il percorso QEMU normativo resta qemu64. Questo profilo esercita il fallback xAPIC: il kernel verifica IA32_APIC_BASE, installa un mapping MMIO uncacheable ristretto e verifica il registro SVR. Il percorso x2APIC è condizionale alla feature CPUID e verifica i registri MSR di base/SVR; non è esposto dal profilo QEMU qemu64 usato nella CI.

La calibrazione PIT e il timer periodico Local APIC sono verificati in BIOS e UEFI/OVMF. La CI non certifica configurazioni CPU fisiche né tutti i modelli di APIC.

# x86-64 CPU Requirements — Initial Baseline

**Status:** proposta tecnica M1 in attesa di approvazione del fondatore; vedere ADR 0017. Non dichiarare una matrice hardware supportata finché la proposta non è accettata e i test CI sul commit finale non sono PASS.

## Piattaforma e baseline proposta

La piattaforma iniziale è x86-64 (ADR 0002). Per M1 si propone la baseline **x86-64-v1**:

- CPU x86-64 in long mode; PAE e MSR sono prerequisiti architetturali del long mode.
- Paging x86-64 a quattro livelli richiesto tramite Limine e verificato dal kernel.
- Generazione codice C con `-march=x86-64`; il kernel usa anche `-mgeneral-regs-only`.
- Nessuna istruzione FPU/SIMD è ammessa nel percorso early-kernel M1, verificata dal controllo ELF.
- Modello CPU normativo per i test QEMU: `qemu64`, esplicitato per BIOS e UEFI.
- NX non è dichiarato requisito minimo M1: il protocollo Limine lo abilita se disponibile. M1 non modifica le page table e non promette W^X hardware quando NX manca.
- APIC, timer, SMP, gestione FPU e feature CPU successive sono fuori dal perimetro M1.

Questa è una proposta e non amplia l'approvazione già presente in ADR 0002. La baseline diventa vincolante solo dopo approvazione esplicita del fondatore.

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

## Questioni da approvare

1. Accettare o modificare la baseline x86-64-v1 proposta in ADR 0017.
2. Confermare il modello QEMU normativo `qemu64`.
3. Confermare NX facoltativo per M1 e rinviare la policy di protezione hardware alla milestone memoria.

## Fonti normative

- ADR 0002 — piattaforma iniziale x86-64.
- ADR 0007 — protocollo Limine e revisione fissata.
- ADR 0017 — proposta CPU M1, stato Proposed.
- Limine Boot Protocol, commit immutabile `877c2d4c50e170575f8b8e7fbf7b8fa89b1dc157`, sezioni ABI x86-64, memory layout e machine state.

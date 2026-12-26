# ADR 0017 — Baseline CPU x86-64 per M1

- **Stato:** Accepted — approvato esplicitamente dal fondatore il 2026-12-22.
- **Data:** 2026-12-22.
- **Milestone:** M1.
- **Autorità:** decisione approvata esplicitamente dal fondatore il 2026-12-22, in risposta alla raccomandazione tecnica del Coordinator.

## Contesto

ADR 0002 accetta x86-64 come piattaforma iniziale, ma lascia aperti il minimo CPU e il bitmap delle feature. M1 richiede un contratto verificabile per evitare che il target del compilatore o il modello CPU predefinito di QEMU vengano scambiati per una promessa di compatibilità.

Il contratto Limine fissato dal progetto richiede long mode e paging x86-64; l'handoff x86-64 usa System V ABI senza FP/SIMD. La specifica garantisce NX attivo solo se disponibile, quindi M1 non deve dichiarare NX come requisito universale senza una decisione separata.

## Decisione approvata

Adottare **x86-64-v1** come baseline minima di RadishOS M1, con le condizioni seguenti, approvate dal fondatore:

1. CPU x86-64 in long mode, con PAE e MSR necessari al long mode.
2. Paging a quattro livelli; il kernel richiede e valida la modalità tramite Limine e non abilita LA57.
3. Il codice kernel M1 viene compilato con `-march=x86-64` e `-mgeneral-regs-only`; non deve contenere istruzioni oltre x86-64-v1 né istruzioni FPU/SIMD.
4. Nessun uso di FPU/SIMD durante l'handoff o nel kernel M1. La presenza di SSE2 nella baseline non equivale a usarlo.
5. NX è **facoltativo in M1**: il kernel non modifica le page table e non promette W^X hardware quando NX non è disponibile. Una milestone che richieda protezione NX deve introdurre un controllo esplicito e un requisito dedicato.
6. Il modello normativo QEMU per CI è `qemu64`, esplicitato nei test BIOS e UEFI.
7. APIC, timer, SMP, FPU ownership e inizializzazione estesa delle feature CPU restano fuori da M1 e vengono specificati nelle milestone pertinenti.

## Verifica richiesta

- Build con `-march=x86-64` e `-mgeneral-regs-only`.
- Verificatore ELF che rifiuta istruzioni FPU/SIMD e controlla i segmenti ELF.
- Boot positivo e negativo con QEMU `-cpu qemu64` sia BIOS sia UEFI.
- Registrazione di versione QEMU, modello CPU, versione OVMF, exit code, marker seriale e hash degli artefatti.
- Nessuna affermazione di compatibilità con modelli CPU reali non testati.

## Alternative considerate

- **x86-64-v2 o superiore:** non necessaria per il boot minimale e restringe inutilmente la compatibilità.
- **CPU model `host`:** non riproducibile tra runner e host differenti.
- **CPU model QEMU implicito:** non documenta la baseline testata e può cambiare con la configurazione.

## Conseguenze

La baseline rende esplicito il target minimo e il modello CI. Non costituisce una certificazione di hardware fisico; i test QEMU dimostrano solo il comportamento nel modello emulato. La proposta non autorizza a dichiarare supporto per NX o per feature CPU successive.

## Riferimenti

- ADR 0002 — Piattaforma iniziale x86-64.
- `docs/spec/cpu-requirements.md`.
- Limine Boot Protocol, commit immutabile `877c2d4c50e170575f8b8e7fbf7b8fa89b1dc157`, sezioni x86-64 ABI, memory layout e machine state.

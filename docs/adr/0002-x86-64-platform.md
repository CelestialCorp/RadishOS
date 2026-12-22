# ADR 0002 — Piattaforma iniziale x86-64

- **Stato:** Proposed.
- **Milestone:** M0/M1.
- **Autorità:** proposta tecnica; non ancora approvata come contratto minimo hardware.

## Contesto

Il codice e la roadmap correnti hanno come target iniziale x86-64. Il target di compilazione x86_64-unknown-none-elf non definisce da solo il minimo processore supportato.

## Proposta

Usare x86-64 come piattaforma iniziale del progetto e documentare separatamente il minimo CPU, le feature obbligatorie, la modalità di paging, NX, FPU/SSE e il modello QEMU normativo.

## Questioni aperte

- Baseline architetturale minima e modello CPU QEMU.
- Obbligatorietà di NX e feature CPUID.
- Politica FPU/SSE per l'avvio precoce e per le milestone successive.
- Eventuale supporto futuro ad altre architetture.

## Conseguenze

Nessuna generazione CPU o feature opzionale viene implicitamente richiesta. Il contratto minimo deve essere approvato e testato prima di dichiarare la compatibilità hardware.

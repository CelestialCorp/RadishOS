# ADR 0002 — Piattaforma iniziale x86-64

- **Stato:** Accepted per la piattaforma iniziale.
- **Milestone:** M0/M1.
- **Autorità:** piattaforma x86-64 approvata; minimo modello CPU e feature bitmap restano esplicitamente fuori dal perimetro di questa decisione.

## Contesto

Il codice e la roadmap correnti hanno come target iniziale x86-64. Il target di compilazione x86_64-unknown-none-elf non definisce da solo il minimo processore supportato.

## Decisione

Usare x86-64 in long mode come unica piattaforma iniziale del progetto. Per il primo boot M1 si richiede paging x86-64 a quattro livelli secondo il contratto Limine accettato in ADR 0007. Il codice early kernel non usa FPU/SIMD e viene compilato con `-mgeneral-regs-only`.

Questa decisione non dichiara ancora un minimo modello CPU commerciale né un profilo completo di feature CPUID. Questi requisiti sono stati fissati per M1 nell'ADR 0017 Accepted: baseline x86-64-v1, paging a quattro livelli, NX facoltativo e modello QEMU `qemu64`. La decisione non certifica hardware fisico.

## Questioni aperte

- La baseline M1 è definita da ADR 0017; le feature aggiuntive, FPU ownership e protezione NX hardware restano da specificare nelle milestone successive.
- Eventuale supporto futuro ad altre architetture.

## Conseguenze

Nessuna generazione CPU commerciale o feature opzionale viene implicitamente richiesta. Il target di compilazione non equivale a una dichiarazione di compatibilità hardware; il minimo CPU, NX e feature CPUID sono gate M1.

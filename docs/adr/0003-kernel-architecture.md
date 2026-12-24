# ADR 0003 — Stile dell'architettura kernel

- **Stato:** Accepted (perimetro M5).
- **Milestone:** M5.
- **Autorità:** approvato dal fondatore il 2026-12-23.

## Contesto
RadishOS richiede isolamento reale tra kernel e processi user-space, con servizi e driver collocati in modo esplicito. La sola separazione delle directory non è un confine di sicurezza.

## Decisione
RadishOS adotta per M5 un'**architettura ibrida**:
- Il kernel mantiene primitive privilegiate e enforcement: transizioni CPU, memoria, scheduling, syscall entry, IPC core, handle/capability enforcement, interrupt e allocazione DMA.
- Processi applicativi e processo iniziale operano in Ring 3, con address space e stack utente separati.
- I componenti bootstrap indispensabili possono restare nel kernel.
- Servizi e driver futuri possono migrare in user space quando esistono mediazione IRQ/MMIO/DMA, recovery e contratti IPC verificabili.
- Non è richiesto che ogni driver futuro sia user-space e non viene approvato un framework generale.

## Alternative considerate
- Monolitico modulare: IPC iniziale più semplice, ma non basta come confine di privilegio per processi M5.
- Microkernel puro: maggiore separazione, ma trasferimento immediato di molti meccanismi e driver aumenta rischio e complessità bootstrap.
- Ibrido: mantiene nel kernel l'enforcement minimo e consente servizi isolati; scelto per M5.

## Conseguenze
Ogni processo user-space deve avere address space realmente isolato e transizioni CPL3/CPL0 verificate. IPC/capability non sostituiscono MMU. Il kernel resta trusted computing base. La collocazione driver è delimitata da ADR 0006. SMP, VFS e lifecycle completo dei servizi restano fuori M5.

## Limiti
Decisione approvata per la baseline M5. Lo stato dell'implementazione e le relative prove sono registrati in `docs/roadmap/m5-userspace.md`; questo ADR conserva il solo contratto architetturale e non sostituisce le verifiche.

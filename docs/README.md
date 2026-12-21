# Documentazione RadishOS

Questa directory raccoglie specifiche, decisioni architetturali (ADR), roadmap e guide di sviluppo. L'indice descrive i documenti presenti; le sezioni future sono indicate separatamente.

## Specifiche presenti

- [Architettura generale](spec/architecture.md) — panoramica non vincolante, con decisioni aperte esplicitate.
- [Confini kernel/user space](spec/kernel-boundaries.md).
- [Requisiti CPU x86-64](spec/cpu-requirements.md) — baseline iniziale, requisiti minimi ancora da fissare.
- [Processo di boot](spec/boot-process.md).
- [Layout della memoria virtuale](spec/memory-layout.md) — proposta non ancora approvata.
- [Gestione degli errori](spec/error-handling.md).
- [Responsabilità e ownership dei dispositivi](spec/device-ownership.md).
- [Profilo di portabilità POSIX v0](spec/posix-portability-v0.md).
- [Strategia dei test](spec/testing-strategy.md).

## ADR presenti

- [Indice ADR](adr/README.md).
- [ADR 0006 — Collocazione dei driver](adr/0006-user-space-drivers.md): scelta rinviata.
- [ADR 0013 — Toolchain](adr/0013-toolchain.md): famiglia LLVM/Clang + LLD approvata; versioni aperte.
- [ADR 0014 — POSIX v0](adr/0014-posix-portability-v0.md): profilo guidato dalle applicazioni.
- [ADR 0015 — Review](adr/0015-review-process.md): tre esiti e processo PR.
- [ADR 0016 — Licenza](adr/0016-project-license.md): scelta ancora aperta.

## Guide disponibili

- [Build del kernel canary](development/build.md).
- [Convenzioni di codice](development/coding-style.md).
- [Toolchain](../toolchain/README.md).
- [Responsabilità del kernel](../kernel/README.md).

## Policy repository

- [Contribuire](../CONTRIBUTING.md).
- [Codice di condotta](../CODE_OF_CONDUCT.md).
- [Sicurezza](../SECURITY.md).
- [Componenti di terze parti](../THIRD_PARTY.md).

## Sezioni future

Le directory e i documenti `user/` e `release/`, insieme alle ulteriori
specifiche previste nella struttura complessiva, saranno aggiunti nelle
milestone indicate dalla roadmap. Non sono presentati come contenuti già
implementati.

Le decisioni non ancora approvate devono restare proposte, rinviate o aperte;
un documento pianificato non costituisce di per sé un'ADR approvata.

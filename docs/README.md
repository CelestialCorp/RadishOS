# Documentazione RadishOS

Questa directory raccoglie specifiche, decisioni architetturali (ADR), roadmap e guide di sviluppo. Le funzionalità future sono indicate separatamente e non sono presentate come implementate.

## Specifiche presenti

- [Principi di progettazione](spec/design-principles.md).
- [Architettura — panoramica](spec/architecture.md).
- [Confini kernel/user space](spec/kernel-boundaries.md).
- [Requisiti CPU x86-64](spec/cpu-requirements.md).
- [Layout degli indirizzi virtuali](spec/memory-layout.md) — decisione iniziale accettata in ADR 0008.
- [Processo di boot](spec/boot-process.md) — contratto approvato per il primo percorso M1.
- [Ownership dei dispositivi](spec/device-ownership.md).
- [Gestione degli errori](spec/error-handling.md).
- [Profilo di portabilità POSIX v0](spec/posix-portability-v0.md).
- [Strategia dei test](spec/testing-strategy.md).

## Decisioni e pianificazione

- [Indice ADR](adr/README.md).
- [Roadmap M0](roadmap/m0-foundation.md).
- [Roadmap M1 — build e primo boot](roadmap/m1-boot.md).
- [ADR 0001–0008, 0010–0011, 0013–0016](adr/README.md) — registro decisioni, con stati Proposed/Open/Deferred/Accepted espliciti.
- [ADR 0007 — Limine](adr/0007-bootloader-limine.md) — decisione accettata.

## Guide disponibili

- [Convenzioni di codice](development/coding-style.md).
- [Build del kernel](development/build.md).
- [Build e avvio QEMU](development/run-qemu.md).
- [Test M1](development/testing.md).
- [Toolchain](../toolchain/README.md).
- [Responsabilità del kernel](../kernel/README.md).
- [Boot info e memory map](../kernel/boot/README.md).
- [Driver bootstrap](../kernel/drivers/README.md).
- [Libreria kernel](../libk/README.md).

## Sezioni future

Le directory e i documenti `user/` e `release/`, insieme alle specifiche
relative a memoria dinamica, processi, IPC, capability, servizi, filesystem
e aggiornamenti, saranno completati nelle milestone indicate dalla roadmap.

Le decisioni non approvate devono restare proposte, rinviate o aperte; un
documento pianificato non costituisce di per sé un'ADR approvata.

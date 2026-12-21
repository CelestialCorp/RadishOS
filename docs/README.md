# Documentazione RadishOS

Questa directory raccoglie specifiche, decisioni architetturali (ADR), roadmap e guide di sviluppo. L'indice descrive i documenti presenti; le sezioni future sono indicate separatamente.

## Documenti di specifica presenti

- [Architettura — panoramica](spec/architecture.md).
- [Confini kernel/user space](spec/kernel-boundaries.md).
- [Requisiti CPU x86-64](spec/cpu-requirements.md).
- [Layout degli indirizzi virtuali](spec/memory-layout.md) — proposta non approvata.
- [Processo di boot](spec/boot-process.md) — contratto proposto per M1.
- [Ownership dei dispositivi](spec/device-ownership.md).
- [Gestione degli errori](spec/error-handling.md).
- [Profilo di portabilità POSIX v0](spec/posix-portability-v0.md).
- [Strategia dei test](spec/testing-strategy.md).

## Decisioni e pianificazione

- [Indice ADR](adr/README.md): stati e perimetro delle decisioni.
- [Roadmap M0](roadmap/m0-foundation.md).\n- [Roadmap M1 — build e primo boot](roadmap/m1-boot.md).\n- [ADR 0007 — Limine](adr/0007-bootloader-limine.md) — proposta.\n

## Guide disponibili

- [Convenzioni di codice](development/coding-style.md).
- [Build del kernel](development/build.md).\n- [Build e avvio QEMU](development/run-qemu.md).
- [Test M1](development/testing.md).\n
- [Toolchain](../toolchain/README.md).
- [Responsabilità del kernel](../kernel/README.md).
- [Boot info e memory map](../kernel/boot/README.md).
- [Libreria kernel](../libk/README.md).

## Sezioni future

Le directory e i documenti `user/` e `release/`, insieme alle specifiche relative a memoria, processi, IPC, capability, servizi, filesystem e aggiornamenti, saranno completati nelle milestone indicate dalla roadmap. Non sono presentati come contenuti già implementati.

Le decisioni non approvate devono restare proposte, rinviate o aperte; un documento pianificato non costituisce di per sé un'ADR approvata.

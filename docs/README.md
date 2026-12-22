# Documentazione RadishOS

Questa directory raccoglie specifiche, decisioni architetturali (ADR), roadmap e guide di sviluppo. Le funzionalità future sono indicate separatamente e non sono presentate come implementate.

## Specifiche presenti

- [Principi di progettazione](spec/design-principles.md).
- [Architettura — panoramica](spec/architecture.md).
- [Confini kernel/user space](spec/kernel-boundaries.md).
- [Requisiti CPU x86-64](spec/cpu-requirements.md).
- [Eccezioni e interrupt M2](spec/exception-model.md).
- [Layout degli indirizzi virtuali](spec/memory-layout.md) — decisione iniziale accettata in ADR 0008.\n- [Modello della memoria M3](spec/memory-model.md) — contratto iniziale PMM, paging, VMM e heap.
- [Processo di boot](spec/boot-process.md).
- [Ownership dei dispositivi](spec/device-ownership.md).
- [Gestione degli errori](spec/error-handling.md).
- [Profilo di portabilità POSIX v0](spec/posix-portability-v0.md).
- [Strategia dei test](spec/testing-strategy.md).

## Decisioni e pianificazione

- [Indice ADR](adr/README.md).
- [Roadmap M0](roadmap/m0-foundation.md).
- [Roadmap M1 — build e primo boot](roadmap/m1-boot.md).
- [Roadmap M2 — CPU e interrupt](roadmap/m2-cpu-interrupts.md).\n- [Roadmap M3 — gestione memoria](roadmap/m3-memory.md).
- [ADR 0001–0008, 0010–0018](adr/README.md).

## Guide disponibili

- [Convenzioni di codice](development/coding-style.md).
- [Build del kernel](development/build.md).
- [Build e avvio QEMU](development/run-qemu.md).
- [Debug QEMU/GDB](development/debugging.md).
- [Test M1/M2](development/testing.md).
- [Toolchain](../toolchain/README.md).
- [Responsabilità del kernel](../kernel/README.md).
- [Boot info e memory map](../kernel/boot/README.md).
- [Driver bootstrap](../kernel/drivers/README.md).
- [Libreria kernel](../libk/README.md).

## Sezioni future

Processi, IPC, capability, servizi, filesystem e aggiornamenti saranno completati nelle milestone indicate dalla roadmap.

Le decisioni non approvate devono restare proposte, rinviate o aperte; un documento pianificato non costituisce di per sé un'ADR approvata.

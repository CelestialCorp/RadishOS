# Documentazione RadishOS

Questa directory raccoglie specifiche, decisioni architetturali (ADR), roadmap e guide di sviluppo. Lo stato di ogni milestone è riportato nella roadmap generale e nei relativi documenti di chiusura.

## Specifiche generali

- [Architettura](spec/architecture.md), [principi](spec/design-principles.md) e [confini kernel/user](spec/kernel-boundaries.md).
- [Processo di boot](spec/boot-process.md), [requisiti CPU](spec/cpu-requirements.md) e [layout memoria](spec/memory-layout.md).
- [Modello memoria M3](spec/memory-model.md), [processi M4](spec/process-model.md) e [dipendenze](spec/dependency-map.md).
- [Ownership dispositivi](spec/device-ownership.md), [gestione errori](spec/error-handling.md) e [strategia test](spec/testing-strategy.md).

## Specifiche M5 — user space, sicurezza e I/O

- [ABI nativa](spec/abi.md), [versionamento ABI](spec/abi-versioning.md), [policy compatibilità](spec/compatibility-policy.md) e [syscall](spec/syscall-model.md).
- [IPC](spec/ipc-model.md), [capability](spec/capability-model.md), [sicurezza](spec/security-model.md) e [modello di fiducia](spec/trust-model.md).
- [Ownership device](spec/device-ownership.md), [framework driver](spec/driver-framework.md), [driver bootstrap](spec/bootstrap-drivers.md) e [DMA](spec/dma-model.md).
- [Formato initrd uSTAR](spec/initrd-format.md).

## Roadmap

- [Panoramica M0–M9](roadmap/overview.md).
- [M0 fondazioni](roadmap/m0-foundation.md), [M1 boot](roadmap/m1-boot.md), [M2 CPU/interrupt](roadmap/m2-cpu-interrupts.md).
- [M3 memoria](roadmap/m3-memory.md), [M4 processi](roadmap/m4-processes.md), [M5 user space](roadmap/m5-userspace.md).
- [Registro ADR](adr/README.md).

## Guide

- [Convenzioni di codice](development/coding-style.md), [build](development/build.md), [QEMU](development/run-qemu.md), [debug](development/debugging.md) e [test](development/testing.md).
- [Toolchain](../toolchain/README.md), [kernel](../kernel/README.md), [driver kernel](../kernel/drivers/README.md) e [libk](../libk/README.md).

Le funzionalità M6+ restano separate e non sono incluse nel completamento M5. Le decisioni Deferred/Open non diventano approvate per implicazione.
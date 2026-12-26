# M6 — Servizi e sistemi (device manager, VFS, tmpfs, supervisor, shell)

**Stato:** in remediation — M6 **NON COMPLETATA** allo stato attuale
(2026-12-25): vedi `docs/roadmap/m6-remediation-report.md` per matrice,
difetti F-00..F-16 e decisioni aperte. Branch: `feature/m1-kernel-canary`.

## Obiettivo

Introdurre i primi servizi di sistema user-space di RadishOS, coerenti con l'architettura ibrida approvata (ADR 0003, 0019):

- **Device Manager:** registry dei dispositivi, enumerazione PCI, probe/binding dei driver, gestione dello stato, integrazione capability/IRQ/MMIO/DMA mediate dal kernel.
- **VFS e tmpfs:** namespace capability-based, mount table, risoluzione percorsi, file descriptor, tmpfs in memoria montabile; initrd rimane read-only e distinto.
- **Supervisor:** gestione del ciclo di vita dei servizi (registrazione, avvio, arresto, dipendenze, restart, cleanup, revoca capability).
- **Shell iniziale:** interprete comandi da seriale (`cd`, `exit`, `echo`, `ls`, esecuzione).

Non fanno parte di M6: hotplug, MSI/MSI-X, IOMMU, isolamento DMA hardware, framework generale driver oltre al perimetro documentato, SMP, networking, GUI.

## Confine M5/M6

M5 mantiene: capability IRQ/MMIO/DMA, `kernel/mm/dma.c`, framework driver bootstrap, init/initrd, primitive ABI/processi/IPC. Questi requisiti non vengono spostati in M6. Se una funzionalità M5 risulta mancante come prerequisito per M6, viene completata e documentata.

Per M6 non si dichiara isolamento DMA hardware (nessuna IOMMU configurata né verificata in QEMU).

## Work package

### M6 Foundation — ACPI e I/O APIC

- Parsing RSDP tramite richiesta Limine `limine_rsdp_request`; validazione checksum, firma, versione.
- Selezione e validazione XSDT/RSDT.
- Parsing MADT: estrazione LAPIC, IOAPIC, interrupt source overrides; gestione record non validi e controlli sui limiti.
- Kernel: `kernel/arch/x86_64/firmware/acpi.c`, `kernel/arch/x86_64/firmware/acpi.h`.
- I/O APIC: identificazione istanze, accesso MMIO validato, redirection entries, mascheramento, routing, EOI gestito dal kernel, integrazione con IDT/Local APIC/PIC legacy.
- Kernel: `kernel/arch/x86_64/interrupt/ioapic.c`, `kernel/arch/x86_64/interrupt/ioapic.h`.

### M6a — Device Manager

- Registry dei dispositivi con ciclo di vita (NEW, PROBING, BOUND, ONLINE, OFFLINE, FAILED, REMOVING).
- Identificazione ed enumerazione PCI (riutilizza `kernel/drivers/pci/pci.c` M4).
- Registrazione dispositivi, discovery dei driver, probe e binding.
- Stato dispositivo, associazione driver-dispositivo.
- Capability e autorizzazioni (estende il modello M5: nuovi diritti MMIO/IRQ/DMA).
- Gestione IRQ e MMIO mediate dal kernel; integrazione DMA sicura (nessuna IOMMU).
- IPC con driver user-space; gestione errori, cleanup, revoca risorse, crash del driver, diagnostica.
- File: `servers/devmgr/devmgr.c/.h`, `servers/devmgr/device.c/.h`, `servers/devmgr/driver.c/.h`.
- Documentazione: `drivers/README.md`.

### M6b — VFS e tmpfs

- VFS: mount table, root filesystem, risoluzione percorsi, nodi, file, directory, open/read/write/close, file descriptor, permessi, errori, cleanup, lifetime oggetti.
- Accesso iniziale al namespace autorizzato tramite capability directory.
- Tmpfs in memoria: creazione, lettura, scrittura, directory, lookup, mount, limiti, allocazioni, rilascio risorse.
- Integrazione con initrd (read-only, distinto), processi, syscall, libc, Supervisor, shell.
- File: `servers/vfs/vfs.c/.h`, `servers/vfs/mount.c/.h`, `servers/vfs/node.c/.h`, `servers/filesystems/tmpfs/tmpfs.c/.h`.
- Documentazione: `docs/spec/filesystem-design.md`.

### M6c — Supervisor

- Registrazione servizi, validazione configurazione, verifica dipendenze, avvio, attesa stato, arresto, rilevamento terminazione, crash, cleanup, revoca capability, restart policy, gestione fallimento dipendenza, prevenzione cicli, diagnostica.
- Stati: NEW, STARTING, RUNNING, STOPPED, FAILED, RESTARTING.
- File: `servers/supervisor/supervisor.c/.h`, `servers/supervisor/service.c/.h`, `servers/supervisor/restart.c/.h`.
- Documentazione: `docs/spec/service-lifecycle.md`, `docs/spec/boot-recovery.md`.

### M6d — Shell

- Lettura riga di comando, parsing, gestione argomenti, esecuzione comandi, gestione errori.
- Comandi: `cd`, `exit`, `echo`, `ls`; esecuzione script se prevista.
- Input/output tramite seriale; integrazione con VFS e processi.
- File: `userland/shell/README.md` + implementazione.

### ABI e syscall

- Nuova syscall `RADISH_SYSCALL_DEVICE_ENUMERATE` (numero 15); `RADISH_SYSCALL_COUNT` da 15 a 16.
- `RADISH_RIGHT_MASK` **resta `0xful`** (ADR 0019 §3, codice invariato): i diritti device MMIO/IRQ/DMA sono kernel-internal (`RADISH_DEV_RIGHT_*`), non capability rights derivabili.
- Numero 16 `RADISH_SYSCALL_PROCESS_SPAWN`: implementato con sorgente
  esclusivamente initrd e dati riservati zero.
- Numero 17 `RADISH_SYSCALL_PROCESS_WAIT`: attesa autorizzata, raccolta
  una tantum e cleanup del processo terminato.
- Il conteggio syscall è 19 per includere anche `CONSOLE_READ` al slot 18.
- Versione ABI resta 1; nessuna compatibilità POSIX generale.

## Test

- `tests/kernel/test_process.c` e fixture Ring 3 nell'initrd: PROCESS_SPAWN
  e PROCESS_WAIT, capability e autorizzazioni, immagini non valide,
  terminazioni normali/per fault, raccolta singola e cleanup su errore.
- `tests/integration/test_devmgr.c`: registry, errori, dispositivi assenti, registrazioni duplicate, autorizzazioni negate, cleanup.
- `tests/integration/test_vfs.c`: mount, root, creazione, lookup, lettura, scrittura, directory, percorsi, autorizzazioni, fd non validi, limiti memoria, errori, cleanup, casi limite.
- `tests/integration/test_supervisor.c`: avvio, arresto, crash, restart, dipendenze, errori, cleanup.
- Test negativi: input non valido, handle non valido, capability assente/revocata, dispositivo assente, BAR non valida, tabella ACPI malformata, indirizzo fuori limite, IRQ non disponibile, DMA non valido, buffer in-flight, crash driver, fallimento servizio, dipendenza mancante, restart non consentito, file inesistente, permessi insufficienti, fd non valido, memoria insufficiente, path malformato.

## Criteri di uscita

- Build completa (kernel, userland, initrd) senza warning né errori.
- Tutti i test M1–M5 esistenti passano (regressione).
- Tutti i nuovi test M6 passano (positivi e negativi).
- QEMU BIOS: avvio, ACPI, interrupt, Device Manager, VFS, tmpfs, Supervisor, shell.
- QEMU UEFI: stesso set, ove supportato dalla piattaforma.
- Documentazione completa e coerente con il codice implementato.
- Nessuna regressione conosciuta; nessun TODO critico.

## Limitazioni esplicite

- Nessuna IOMMU: nessun isolamento DMA hardware dichiarato.
- Nessun hotplug, MSI/MSI-X.
- Nessun accesso MMIO/IRQ/DMA diretto a processi user-space non autorizzati.
- Driver user-space isolati tramite IPC e capability; il kernel mantiene ownership di tutte le risorse hardware.

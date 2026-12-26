# Modello di sicurezza M5

**Stato:** modello approvato attraverso ADR 0003–0006, 0009 e 0011; enforcement M5 implementato nei confini descritti qui. Non è una certificazione di sicurezza né una revisione indipendente.

## Obiettivi

- Isolare i processi Ring 3 dal kernel e dagli altri processi mediante address space separati e mapping user/supervisor.
- Trattare ogni parametro user come input non fidato; validare range, canonicalità, permessi e dimensioni prima di copiarlo.
- Esporre oggetti kernel soltanto tramite handle locali e capability tipizzate con diritti minimi.
- Limitare IPC, initrd e DMA a contratti con dimensioni e lifetime espliciti.

## Confini fidati

- **Kernel:** TCB M5; gestisce transizioni privilegio, page tables, scheduler, syscall, uaccess, capability, IPC, parser initrd e driver bootstrap.
- **Processi user-space:** non fidati; possono essere malformati o compromessi. Ogni richiesta deve essere validata dal kernel.
- **Initrd:** input non fidato fino al completamento della validazione uSTAR e dell'ELF.
- **VirtIO QEMU:** dispositivo trusted nel profilo M5 perché non è configurata una IOMMU; i buffer DMA restano kernel-owned.
- **Firmware, hypervisor e hardware fisico:** fuori dalla prova QEMU; non è rivendicata una catena di trust hardware.

## Enforcement implementato

- User page mapping limitato alla metà user; i mapping kernel restano supervisor-only.
- `uaccess` rifiuta indirizzi non canonici, overflow, pagine non mappate, pagine supervisor e destinazioni non scrivibili.
- ELF64: validazione di header, program header, range, entry point, segmenti e collisioni; PT_LOAD distinti non possono condividere una pagina 4 KiB e i segmenti W+X sono rifiutati. Le pagine non eseguibili usano NX quando disponibile.
- Syscall: numero e argomenti ABI validati; puntatori passano da uaccess; ritorno user verifica RIP/RSP/RFLAGS.
- Capability: handle con generazione, tipo oggetto e diritti specifici; derivazione strettamente riduttiva; revoca dell'albero derivato; mutazioni dell'albero e controlli sensibili protetti dalla preemption single-CPU.
- IPC: endpoint bounded, messaggi versionati, payload limitato, trasferimento capability esplicito.
- Initrd: parser uSTAR read-only con checksum, limiti, path e tipi verificati.
- DMA: buffer kernel dedicati e direzione/lifetime verificati; nessuna pretesa IOMMU.

## Limiti espliciti

- NX è facoltativo sulla baseline CPU; non si rivendica W^X hardware quando NX non è disponibile.
- Nessuna protezione da kernel compromesso, firmware malevolo, hypervisor ostile o dispositivo DMA malevolo.
- Nessuna IOMMU, SMP, driver IRQ user-space, VFS, shared memory generalizzata o recovery servizi in M5.
- I test QEMU dimostrano il comportamento nel profilo virtuale configurato, non la sicurezza su hardware fisico.

## Evidenze

Test kernel e userland: `tests/kernel/test_usermode.c`, `tests/kernel/test_ipc.c`, `tests/kernel/test_capability.c`, `tests/kernel/test_initrd.c`, `tests/kernel/test_dma.c`, `userland/tests/`. La matrice automatizzata è in `tools/qemu-boot-test.sh`.
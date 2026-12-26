# ADR 0019 — Architettura M6: servizi, device manager, VFS, tmpfs, supervisor, shell

- **Stato:** Accepted (perimetro M6)
- **Milestone:** M6
- **Data:** 2026-12-25
- **Autorità:** decisione dell'agente di ingegneria, coerente con ADR 0003–0006, 0011 approvati.

## Contesto

M5 fornisce: esecuzione Ring 3, ABI nativa v1, IPC basato su endpoint con capability, handle table con derivazione e revoca, initrd uSTAR read-only, primo processo init, DMA kernel-only per VirtIO Block bootstrap, polling senza interrupt.

M6 introduce i primi servizi di sistema: device manager, VFS, tmpfs, supervisor e shell iniziale. Non esiste ancora un framework generale per i driver (ADR 0006 lo mantiene Deferred), né una IOMMU (nessun isolamento DMA hardware).

## Decisione

### 1. Architettura generale (ibrida, ADR 0003)

Il kernel rimane il trusted computing base: possiede IRQ, MMIO/PIO, bus mastering, allocazione DMA, tabelle pagine, capability objects e IDT. I servizi M6 (devmgr, VFS, tmpfs, supervisor, shell) eseguono in user space come processi Ring 3 isolati e comunicano col kernel tramite IPC e capability.

Non si introduce un secondo percorso di boot. L'init M5 esistente resta il primo processo user-space. Il Supervisor M6 è avviato da init (o direttamente dal kernel, tramite initrd) come un servizio user-space; non sostituisce init.

### 2. Device Manager (servers/devmgr/)

Il Device Manager è un processo user-space che:

- Possiede il registry dei dispositivi in user space (tabella interna, non struttura kernel).
- Riceve dal kernel le informazioni di enumerazione PCI e ACPI tramite una nuova syscall `DEVICE_ENUMERATE` (numero 15) e tramite capability `RADISH_OBJECT_DEVICE` con diritto `QUERY`.
- Espone ai driver user-space la registrazione, il discovery, il probe e il binding attraverso endpoint IPC dedicati.
- Non accede direttamente a registri hardware: ogni operazione privilegiata (MMIO, IRQ, DMA) è richiesta al kernel tramite capability mediate e validata.
- Gestisce lo stato dei dispositivi: NEW, PROBING, BOUND, ONLINE, OFFLINE, FAILED, REMOVING.
- Gestisce errori, cleanup e revoca delle risorse in caso di crash del driver.

### 3. Capability e autorizzazioni (estensione M5)

Il modello M5 (capability tipizzate, handle locali, derivazione riduttiva, revoca ricorsiva) è esteso, non sostituito:

- Nuovi diritti device (kernel-internal, non capability rights): `RADISH_DEV_RIGHT_MMIO` (0x10), `RADISH_DEV_RIGHT_IRQ` (0x20), `RADISH_DEV_RIGHT_DMA` (0x40) — validati dal kernel tramite percorsi syscall dedicati, mai derivabili via `cap_derive`. `RADISH_RIGHT_MASK` resta `0xful` (M5 invariato).
- Oggetto `RADISH_OBJECT_DEVICE` conserva `QUERY` + `DELEGATE` (M5); i diritti device MMIO/IRQ/DMA sono kernel-internal (`RADISH_DEV_RIGHT_*`) e validati tramite syscall dedicati, non tramite `cap_derive`. `RADISH_RIGHT_MASK` resta `0xful`.
- L'authority `RADISH_OBJECT_PROCESS_MANAGER` (`3`) prepara il modello per la futura creazione di processi con `SPAWN` (`0x1`) + `DELEGATE` (`0x8`). SPAWN è valido solo per PROCESS_MANAGER e condivide il valore numerico `0x1` con SEND, interpretato dal tipo dell'oggetto. Il tipo non è creabile da syscall user-space generiche e nessuna concessione bootstrap a init o Supervisor è effettuata da questo blocco. Formalizzazione in ADR 0021.
- Ogni operazione MMIO/IRQ/DMA richiede il corrispondente diritto kernel-internal validato dal kernel.

### 4. MMIO

Modello unico: proprietà delle BAR in capo al kernel; validazione di intervalli, allineamento e larghezza; attributi di cache (UC per MMIO dispositivo); autorizzazione per capability; revoca e cleanup in caso di crash del driver. Nessun mapping diretto user-space non mediato: il kernel esegue il mapping e lo revoca.

### 5. IRQ e I/O APIC

Proprietà dell'I/O APIC in capo al kernel. Inizializzazione da ACPI MADT; gestione delle redirection entries; routing; mascheramento; EOI resta responsabilità del kernel (non delegato a driver user-space). Un solo contratto di consegna IRQ: notifica tramite IPC endpoint al driver registrato, con capability `IRQ` validata dal kernel.

### 6. DMA

Nessuna IOMMU: nessun isolamento DMA hardware dichiarato. Buffer DMA gestiti dal kernel, proprietà esplicita, stato in-flight tracciato, nessun riutilizzo finché il dispositivo non completa o quiesce. In caso di crash del driver, i buffer in-flight restano pinned e il dispositivo è marcato offline.

### 7. VFS e tmpfs

VFS è un processo user-space che gestisce mount table, risoluzione dei percorsi, nodi, file descriptor (capability) e permessi. L'accesso iniziale al namespace è autorizzato tramite capability directory (root capability) concessa dal kernel all'avvio.

Tmpfs è un filesystem in memoria, montabile, con creazione/lettura/scrittura/directory/lookup/allocazione/rilascio. L'initrd rimane read-only e distinto dal VFS; non è trasformato implicitamente in filesystem scrivibile.

### 8. Supervisor

Il Supervisor è un processo user-space che gestisce il ciclo di vita dei servizi: registrazione, avvio, arresto, stato, dipendenze, ordine di avvio, rilevamento terminazione, cleanup, revoca capability, politiche di restart. Stati: NEW, STARTING, RUNNING, STOPPED, FAILED, RESTARTING. Prevenzione cicli nelle dipendenze; restart limitati (max tentativi).

### 9. Bootstrap del Supervisor

Unico percorso coerente: il kernel carica init da initrd (percorso M5 esistente); init avvia il Supervisor dall'initrd; il Supervisor riceve una capability di bootstrap (QUERY sui dispositivi + endpoint IPC) e avvia i servizi registrati. Prima che VFS sia disponibile, i servizi usano initrd. Dopo il mount di tmpfs/VFS, la transizione avviene tramite mount table del VFS.

### 10. Shell

Shell iniziale in userland (`userland/shell/`): lettura riga di comando, parsing, esecuzione comandi, `cd`, `exit`, `echo`, `ls`. Input/output via seriale. Integrata con VFS e processi.

### 11. Syscall (estensione ABI v1)

Nuova syscall `RADISH_SYSCALL_DEVICE_ENUMERATE` (numero 15): restituisce al chiamante una lista enumerata di dispositivi PCI/ACPI con indirizzi BAR, IRQ e tipo. `RADISH_SYSCALL_COUNT` passa da 15 a 16. Nessun numero già usato viene riassegnato; la versione ABI resta 1.

## Alternative considerate

- Kernel-space device manager: rifiutato, romperebbe l'isolamento user-space dei driver approvato in ADR 0003/0006.
- Driver user-space con accesso MMIO diretto: rifiutato, senza IOMMU non si può garantire sicurezza.
- Supervisor come sostituzione di init: rifiutato, romperebbe l'avvio M5 esistente.
- IOMMU per DMA isolation: rifiutato, non implementata né verificata in QEMU.

## Conseguenze

- Nuovi file: kernel ACPI, I/O APIC, servers/devmgr/*, servers/vfs/*, servers/filesystems/tmpfs/*, servers/supervisor/*, userland/shell/*, test d'integrazione, documentazione.
- `RADISH_SYSCALL_COUNT` da 15 a 16. `RADISH_RIGHT_MASK` resta `0xful` (M5 invariato), come stabilito in §3: i diritti MMIO/IRQ/DMA sono kernel-internal (`RADISH_DEV_RIGHT_*`, 0x10/0x20/0x40) e non capability rights. Una versione precedente di questa riga indicava erroneamente `0x7ful`; il codice (`include/abi/capability.h`) e §3 sono la decisione approvata.
- Nessun cambiamento a `main`; lavoro su `feature/m1-kernel-canary`.
- Limite documentato: nessuna IOMMU, nessun isolamento DMA hardware, nessun hotplug, nessun MSI/MSI-X.

## Addendum di stato (2026-12-25, remediation M6)

Registrato senza modificare la decisione approvata:

- Il numero di syscall 16 (`RADISH_SYSCALL_PROCESS_SPAWN`) è stato allocato
  in `include/abi/syscall.h` (con `RADISH_SYSCALL_COUNT` 17) da un commit
  successivo, ma il contratto della syscall non è definito: l'handler
  restituisce `RADISH_ERR_UNSUPPORTED` e ADR 0020 la elenca tra le
  questioni aperte. §11 resta valida per il numero 15.
- Il bootstrap §9 (init avvia il Supervisor) non è l'implementazione
  corrente: il kernel avvia init, devmgr e supervisor direttamente
  dall'initrd (`kernel/kernel.c`, `initrd_boot_*`); VFS e shell non sono
  avviati da alcun percorso. La riconciliazione richiede una decisione
  (vedi `docs/roadmap/m6-remediation-report.md`, §F).

# M6 — Report di audit e remediation

**Branch di sessione:** `arena/c83f8e99-radishos` (vedi §A per la nota sul branch
autorizzato dal mandato). **Base:** `feature/m1-kernel-canary` @
`2ae73185b78dc96428e34b5b05a1ab2c853df145`. **Data audit:** 2026-12-25.

> Questo documento nasce come report di Fase 1 (audit pre-modifiche) e viene
> aggiornato a ogni blocco con difetti confermati, correzioni e test eseguiti.
> Lo stato finale (§13 del mandato) è in fondo al documento.

## A. Stato Git (Fase 1)

| Voce | Valore |
| --- | --- |
| Repository | `/home/user/RadishOS` (`CelestialCorp/RadishOS`) |
| Branch corrente | `arena/c83f8e99-radishos` |
| HEAD iniziale | `2ae73185b78dc96428e34b5b05a1ab2c853df145` ("upadte") |
| Remoto `feature/m1-kernel-canary` | `2ae73185b78dc96428e34b5b05a1ab2c853df145` (HEAD == remoto) |
| Remoto `main` | `1c8646da7f559ab05e3242e40ad41b978b8d1e3d` (invariata) |
| Worktree | pulito a inizio audit |
| Storia recente | `2ae7318` (IPC transazionale/capability) ← `aeb61c6` ← `6a9b99d` ← `886312e` (M6 remediation F-01/F-02, spawn stub) ← `a58fe69` (M6 services) ← M5 closeout |

**Nota sul branch.** Il mandato chiede di lavorare su
`feature/m1-kernel-canary`. La sessione operativa è però agganciata al branch
`arena/c83f8e99-radishos` (creato dalla piattaforma dal commit base, che è
esattamente il tip di `feature/m1-kernel-canary`): per vincolo di piattaforma
il lavoro viene committato e pubblicato solo su quel branch, senza switch,
merge o riscritture. `main` non viene in alcun caso modificata. La
destinazione finale resta `feature/m1-kernel-canary` tramite PR.

## B. Matrice requisiti M6 (audit Fase 1)

Legenda stati: PASS = implementato e verificato da test reale; PARTIAL =
implementato in parte o senza test convincente; FAIL = difetto confermato;
UNKNOWN = non verificabile nell'ambiente.

| Blocco | Requisito | Evidenza nel codice | Test | Stato |
| --- | --- | --- | --- | --- |
| IPC | `sender_pid` acquisito dal kernel in `IPC_SEND`, conservato nel messaggio, restituito da `IPC_RECV` (R8) | `kernel/sys/syscall.c: message.sender_pid = process_pid(process)`; `endpoint_message_t.sender_pid`; `radish_ipc_recv_from` in libc | `userland/tests/ipc_receiver.c` (2 sender, PID distinti/autenticati), `tests/kernel/test_ipc.c` — solo QEMU, non eseguiti in locale | PARTIAL (codice corretto a lettura; evidenza QEMU/CI mancante) |
| IPC | Ricezione transazionale (valida buffer/PID → riserva FIFO+slot → copie → commit/dequeue → rollback) | `sys_ipc_recv`: validazione `uaccess_output_ok` prima della riserva, `handle_table_reserve`, copie fuori dalla sezione critica esterna, commit coordinate `endpoint_receive_commit`+`handle_table_commit_reservation`, revert su fallimento slot | `ipc_receiver.c` fasi 0–3 (ptr PID invalido, buffer piccolo, ptr nullo, overlap, fault injection `syscall_test_fail_ipc_copy_after(1)` in `test_ipc.c`), `test_capability.c` — solo QEMU | PARTIAL |
| Capability | Primitive reserve/commit/abort/lookup/lookup_raw/close/revoke/insert; reservation invisibile ai lookup normali | `kernel/capability/handle_table.c`: slot riservato `cap==NULL && reserved`, lookup/lookup_raw/close/revoke lo rifiutano, abort bumpa la generazione | `tests/kernel/test_capability.c` (QEMU) | PARTIAL |
| Capability | ADR 0020 (identità mittente + reply capability) approvata | ADR marcata **Proposed** ma già implementata nel kernel e descritta come completata in `docs/spec/ipc-model.md` | — | FAIL documentale (stato ADR incoerente con l'implementazione; serve approvazione formale, non autocertificazione) |
| Syscall | `PROCESS_SPAWN` (16) funzionante | Handler restituisce sempre `RADISH_ERR_UNSUPPORTED`; **definizione della funzione dentro l'inizializzatore di `syscall_table` con letterale `\n`** → il kernel HEAD **non compila** (confermato con gcc `-fsyntax-only`: errori riga 729/737) | nessuno | **FAIL bloccante (F-00)** |
| Syscall | `DEVICE_ENUMERATE` (15) senza dereferenziare puntatori user | `sys_device_enumerate` scrive direttamente su `entries[written]` (puntatore user) con `memset`/campi, poi `copy_to_user` da user a user; legge solo 2 BAR a 32 bit | nessuno | **FAIL (F-01)** |
| Syscall | Nessuna copia user con interrupt mascherati fuori da uaccess | `sys_cap_derive`, `sys_cap_query`, `sys_device_query` chiamano `copy_to_user` dentro `irq_save()`; `uaccess` maschera internamente durante la copia byte-a-byte | — | FAIL (F-02) |
| VFS | Server avviato (`vfs_main` inizializza root+mount) | `vfs_main` chiama solo `vfs_mount_init()` (no-op); **mai `vfs_init()`** → `g_vfs_root == NULL`, nessun mount: ogni lookup fallisce | `tests/integration/test_vfs.c` host (solo nodi/mount, non il server) | **FAIL (F-03)** |
| VFS | FD per-processo con ownership autenticata | Tabella FD globale senza owner; chiunque conosca un fd numerico può leggere/scrivere/chiudere file altrui; nessun uso di `sender_pid` | nessuno | **FAIL (F-04)** |
| VFS | Reply IPC singolo messaggio header+payload via reply capability (ADR 0020) | Tutti gli handler rispondono con `radish_ipc_send(RADISH_HANDLE_INVALID, &rc, 8, ...)` — destinazione invalida e payload grezzo senza header IPC: il kernel lo rifiuta | nessuno | **FAIL (F-05)** |
| VFS/tmpfs | Write che memorizza realmente i dati; read che restituisce i dati | `vfs_handle_write` aggiorna solo `offset/size`, non copia mai i dati (`tmpfs_grow_data` mai chiamata); `vfs_handle_read` restituisce solo il conteggio, nessun dato | nessuno | **FAIL (F-06)** |
| VFS | Permessi, mount read-only, validazione path/handle | Nessun controllo rights su open/read/write/create; `read_only` del mount ignorato; componenti path >63 caratteri troncati silenziosamente in `vfs_node_resolve`; `flags` letti con `memcpy` oltre `payload_len` | host: solo lookup base | FAIL (F-07) |
| Supervisor | Spawn reale dei servizi, monitoraggio terminazioni, restart | `supervisor_start_service` marca `RUNNING` senza avviare nulla (commento ammesso nel codice); `restart_service` non spawna; loop di monitoraggio bloccato su `recv` (flags 0) quindi il controllo restart è irraggiungibile; nessun rilevamento terminazione | host test verifica solo macchine a stati in memoria e **si aspetta** che restart non spawni | **FAIL (F-08)** |
| Bootstrap | `kernel → init → supervisor → servizi` (ADR 0019 §9) | `kernel/kernel.c` avvia init (che esce subito, non avvia nulla), poi **direttamente dal kernel** devmgr e supervisor via `initrd_boot_*`; VFS e shell **mai avviati** in nessun percorso | — | FAIL (F-09) — deviazione da ADR 0019 |
| Device Manager | Reply coerenti col protocollo IPC (un solo messaggio) | `devmgr_handle_device_list_request` invia header e payload come **due messaggi**; le risposte sono inviate a `devmgr_ep` (endpoint del server stesso) invece che al mittente; `driver_register` memorizza l'endpoint del server come endpoint del driver | host test solo su registry in memoria | **FAIL (F-10)** |
| ACPI | `acpi_find_table` funzionante | Restituisce sempre `false` (stub dichiarato); parsing MADT/XSDT reale in `acpi_init` | nessuno dedicato | PARTIAL (F-11) |
| Interrupt | I/O APIC kernel-owned, nessun controllo HW da user | Init/mask reali; `ioapic_configure_irq/unmask` senza chiamanti; GSI override MADT (ISO) parsati e scartati; nessuna notifica IRQ via IPC ai driver | QEMU in `qemu-test` (non locale) | PARTIAL |
| Shell | Comandi reali da input seriale | Nessun driver di input né syscall di lettura: la shell **simula** `echo/cd/ls` con output hardcoded ed esce subito | nessuno | **FAIL (F-12)** — simulazione, non funzionalità |
| PID | PID mai riutilizzati (ADR 0020 §1) | `task_create`: wrap a 2^64 praticamente irraggiungibile, ma dopo wrap il contatore ripartirebbe da 1 (riuso) | — | PARTIAL minore (F-13) |
| Test host | Harness VFS/Supervisor eseguibili su host | Linkano `userland/libc` (syscall assembly + `exit` interposta): su Linux host uno segue la write accidentale della syscall 1 e l'altro **segfaulta all'uscita** (verificato, exit 139); la CI non esegue questi target | — | FAIL (F-14) |
| CI | Workflow coerente con i test locali | `build.yml`/`tests.yml` trigger solo su `main`/`feature/m1-kernel-canary`; i target `test-vfs/test-supervisor/test-devmgr` non sono eseguiti da nessun workflow | — | FAIL (F-15) |
| Docs | Coerenza maschere diritti | ADR 0019 §3 (codice: `RADISH_RIGHT_MASK == 0xf`) vs ADR 0019 "Conseguenze" e roadmap M6 (`0x7f`); `docs/spec/filesystem-design.md` afferma cleanup FD su crash client (non implementato) | — | FAIL (F-16) |

## C. Difetti confermati (sintesi)

- **F-00 (bloccante):** `kernel/sys/syscall.c` non compila a HEAD (funzione
  `sys_process_spawn` dentro l'inizializzatore di `syscall_table`, più `\n`
  letterale). Introdotto in `886312e`, non corretto da `2ae7318`.
- **F-01:** `sys_device_enumerate` dereferenzia memoria user dal kernel.
- **F-02:** copie `copy_to_user` con IRQ mascherati in derive/query.
- **F-03..F-07:** VFS server morto all'avvio, FD non per-processo, reply
  impossibili, dati mai copiati, permessi assenti.
- **F-08:** Supervisor/Shell simulati; monitoraggio irraggiungibile.
- **F-09:** bootstrap difforme da ADR 0019; VFS/shell mai avviati.
- **F-10:** DevMgr risponde a sé stesso e spezza i messaggi.
- **F-11:** `acpi_find_table` stub.
- **F-12:** shell simulata.
- **F-14:** harness host VFS/Supervisor rotti su host (segfault verificato).
- **F-15/F-16:** CI che non esegue i test M6 host; contraddizioni documentali.

Difetti già risolti prima dell'audit (verificati a lettura, in `aeb61c6`+
`2ae7318`): identità mittente kernel, ricezione transazionale con
reserve/commit/abort, rollback su fault injection della seconda copia,
overflow check in `device_enumerate` su `max_entries * sizeof(entry)`,
leak `cap_handle`-come-puntatore in VFS rimosso (sostituito però da reply
invalide, F-05).

## D. Piano ordinato (sequenziale, per blocchi)

1. **Build/IPC (Blocco 1+7):** ripristinare compilazione; `DEVICE_ENUMERATE`
   senza deref user; copie derive/query fuori da `irq_save`; guardia wrap PID.
   - `PROCESS_SPAWN` resta `ERR_UNSUPPORTED` **dichiarato non implementato**:
     il contratto ABI non è definito (ADR 0020 lo lista tra le questioni
     aperte) — nessuna ABI inventata in questa remediation. Decisione §F.
2. **VFS (Blocco 2):** init+mount reali, FD ownership `sender_pid`, reply
   singolo messaggio via reply-capability con chiusura post-invio, write/read
   con copia dati reale via tmpfs, permessi mount/fd, validazione lunghezze.
3. **DevMgr (Blocco 4):** reply al mittente via reply-capability, messaggio
   singolo per la lista dispositivi.
4. **Supervisor (Blocco 3):** nessuno stato RUNNING finto: spawn impossibile →
   FAILED dichiarato; loop non bloccante. La shell non simula più comandi.
5. **Test (Blocchi 1–6):** harness host con stub espliciti al posto della
   libc userland; nuovi test host VFS (round-trip dati, ownership, permessi)
   e Supervisor (nessun RUNNING finto).
6. **ACPI (Blocco 5):** `acpi_find_table` reale sullo SDT salvato in init.
7. **Doc (Blocco 8) + audit finale (Blocco 9):** correzione maschere diritti,
   stati onesti in roadmap/spec, questo report completato con §13.

Non affrontabili senza decisioni architettoniche (vedi §F): contratto
`PROCESS_SPAWN`, bootstrap init→supervisor vs boot diretto dal kernel,
notifica terminazione processi ai server, input interattivo per la shell,
approvazione formale di ADR 0020.

---

# Report finale (mandato §13)

## A. Stato Git

| Voce | Valore |
| --- | --- |
| Branch di lavoro | `arena/c83f8e99-radishos` (vedi nota in §A iniziale) |
| SHA iniziale | `2ae73185b78dc96428e34b5b05a1ab2c853df145` |
| Commit creati | `7fb154c` fix(sys) build+enumerate · `49391a0` fix(vfs) · `78b6305` fix(devmgr) · `8c3e308` fix(supervisor/shell) · `16ee42f` fix(acpi) · `18d5e95` test+CI · `ae0e14b` docs · `53dc9e1` ci annotations · `a160ac8` fix(ioapic) · questo commit finale (dead-code + report) |
| Stato remoto | branch pubblicato; CI verificata (vedi §D) |
| Worktree | pulito a fine sessione (salvo artefatti ignorati) |
| `main` | **invariata**: `1c8646da7f559ab05e3242e40ad41b978b8d1e3d` (nessuna modifica, nessun merge) |

Nota: `feature/m1-kernel-canary` resta a `2ae7318` finché questo lavoro non
viene integrato via PR/merge da parte dell'utente; la sessione non ha mai
committato direttamente su quel branch (vincolo di piattaforma, §A).

## B. Matrice M6 finale

| Blocco | Stato | Evidenza |
| --- | --- | --- |
| IPC identità mittente + ricezione transazionale | **TESTED** | QEMU kernel test passano in CI (`IPC_IDENTITY/ROLLBACK/COPY_FAILURE:PASS`); due sender distinti, PID autenticati, fault injection seconda copia |
| Capability reserve/commit/abort | **TESTED** | QEMU `test_capability` + `cap_receiver` passano in CI |
| `DEVICE_ENUMERATE` sicura (no deref user, BAR64) | IMPLEMENTED | Esercitata in QEMU al boot di devmgr; nessun test dedicato con assert su contenuto BAR/GSI |
| `PROCESS_SPAWN` | **NOT IMPLEMENTED** | Handler `ERR_UNSUPPORTED` dichiarato; contratto = decisione §F.1 |
| VFS server (init/mount, ownership FD, reply ADR-0020, dati tmpfs) | PARTIAL | Logica interna host-tested (round-trip dati, ownership, permessi); server mai avviato nel boot né esercitato end-to-end con un client |
| tmpfs write/read dati reali | IMPLEMENTED (host-tested) | Test host byte-equality; limite 1 MiB, pool lineare mai liberato singolarmente |
| Device Manager (reply singola, registrazione) | PARTIAL | Registry host-tested; server avviato in QEMU; probe/bind e canale driver persistente **DEFERRED** |
| Supervisor (lifecycle) | PARTIAL | Macchina a stati host-tested; spawn/monitoraggio terminazioni impossibili senza contratto spawn; nessun RUNNING finto |
| Bootstrap kernel→init→supervisor→servizi | **FAIL/deviazione** | Reale: kernel avvia init+devmgr+supervisor diretti; VFS/shell mai avviati. Decisione §F.2 |
| ACPI + I/O APIC | PARTIAL | Init/MADT/IOAPIC esercitati in QEMU; `acpi_find_table` implementata ma senza chiamanti; routing IRQ dispositivi assente |
| Shell | **NOT IMPLEMENTED** | Dichiara il limite ed esce 1; serve ABI input (§F.4) |
| CI/test host M6 | **TESTED** | Nuovi target in CI, verdi (vedi §D) |

## C. Modifiche per file

- `kernel/sys/syscall.c` — F-00 (funzione spawn fuori dalla tabella,
  build ripristinata), F-01 (`DEVICE_ENUMERATE` su buffer kernel +
  `copy_to_user`, 6 BAR con decode 64-bit, classi PCI corrette, range
  check limitato alla tabella PCI), F-02 (derive/query/device_query
  copiano fuori da `irq_save`).
- `kernel/proc/task.c` — F-13: niente riuso PID dopo wrap.
- `kernel/capability/handle_table.{c,h}` — rimossa `handle_table_replace`
  (codice morto: zero chiamanti, verificato con grep).
- `kernel/arch/x86_64/firmware/acpi.c` — F-11: `acpi_find_table` reale.
- `kernel/arch/x86_64/interrupt/ioapic.c` — rimossi globali
  set-but-unused che rompevano `-Werror` (fallimento CI preesistente).
- `userland/servers/vfs/{vfs.c,vfs.h,node.c}`,
  `userland/servers/filesystems/tmpfs/tmpfs.c` — F-03..F-07 (vedi commit
  `49391a0`).
- `userland/servers/devmgr/{devmgr.c,devmgr.h}` — F-10 (vedi `78b6305`).
- `userland/servers/supervisor/{supervisor.c,restart.c}` — F-08 (vedi
  `8c3e308`).
- `userland/shell/shell.c` — F-12: rimossa la simulazione.
- `tests/host/userland_host_stubs.c` (nuovo), `tests/integration/test_vfs.c`,
  `tests/integration/test_supervisor.c`, `make/test.mk` — F-14 + copertura.
- `.github/workflows/{build,tests}.yml` — F-15: host test M6 in CI, trigger
  `arena/*`, annotazione di fallimento con coda dell'evidenza.
- Doc: `README.md`, `drivers/README.md`, `userland/shell/README.md`,
  ADR 0019/0020, roadmap M6, `filesystem-design.md`,
  `service-lifecycle.md`, `ipc-model.md`, questo report.

## D. Test eseguiti

Ambiente locale: **nessun Clang/QEMU nel sandbox** (download asset GitHub
bloccato dal proxy; verificato). Evidenza completa quindi rimota (CI
ufficiale) + host gcc in locale per i test puri.

| Test | Dove | Comando | Esito |
| --- | --- | --- | --- |
| libk string/memory/format | locale gcc 12 | compilazione+esecuzione dirette in `/tmp/radish-host` | PASS (exit 0) |
| test-devmgr (host) | locale + CI | `make test-devmgr` (CI) | PASS |
| test-vfs (host, 49 check) | locale + CI | `make test-vfs` (CI) | PASS (locale exit 0; prima segfault 139 = F-14) |
| test-supervisor (host, 36 check) | locale + CI | `make test-supervisor` (CI) | PASS (locale exit 0) |
| Build completa + verify-boot (llvm-readelf) + negative + reproducible | CI run `51833404073` @ `a160ac8` | workflow `build.yml` | **SUCCESS** (4m51s) |
| QEMU BIOS/UEFI: boot, kernel test M2–M5 (IPC/capability/initrd/DMA/sched), ISO negative | CI run `51833404073` (`make qemu-test`) + run `51833404059` (`tests.yml`) | GitHub Actions | **SUCCESS** entrambe |
| Syntax-check gcc di tutti i sorgenti kernel/userland (80+ file) | locale | `gcc -fsyntax-only` | PASS (0 failure) |
| `make check-format` | locale | `bash tools/check-format.sh` | PASS |

Run CI falliti intermedi (diagnostici, tutti su commit precedenti):
`51832986105`/`51832986113` (F-00 già corretto ma ioapic -Werror),
`51833264281`/`51833264276` (stesso errore ioapic, isolato via annotazione).
Il commit finale viene ri-verificato in CI dopo il push (trigger `arena/*`).

Distinzione onesta: i test QEMU kernel sono **eseguiti** (non solo compilati)
dalla CI; in locale sono stati solo compilati/syntax-checkati. Hardware
fisico: **mai** verificato (solo QEMU, come sempre nel progetto).

## E. Difetti residui

| ID | Gravità | Descrizione | Stato |
| --- | --- | --- | --- |
| R-01 | alta | `PROCESS_SPAWN` non implementato: Supervisor non può avviare servizi | aperto — decisione §F.1 |
| R-02 | alta | Bootstrap difforme da ADR 0019 §9; VFS/shell mai avviati | aperto — decisione §F.2 |
| R-03 | media | Cleanup FD VFS alla morte del client assente (slot leak limitati) | aperto — decisione §F.3 |
| R-04 | media | Shell senza input: NOT IMPLEMENTED | aperto — decisione §F.4 |
| R-05 | media | DevMgr probe/bind e canale driver persistente assenti | aperto — decisione §F.5 |
| R-06 | bassa | ADR 0020 Proposed ma implementata | aperto — approvazione formale §F.6 |
| R-07 | bassa | `acpi_find_table` senza chiamanti; tabelle >1 pagina non validate; ISO MADT scartati; GSI in enumerate sempre 0 ("unknown") | aperto, non bloccante per il boot attuale |
| R-08 | bassa | Helper interni senza chiamanti (`ioapic_configure/mask/unmask_irq`, `tmpfs_free_node`, `vfs_mount_list`): API intesa per framework futuro, non esercitata | documentati, non rimossi |
| R-09 | bassa | Supervisor: nessun backoff temporale sui restart (pacing solo da `yield`); `ALWAYS` non limitato (comportamento da test esistente) | aperto |
| R-10 | bassa | tmpfs: pool lineare 1 MiB mai liberato per-file; crescita alloca un blocco nuovo (vecchio perso nel pool) | limite documentato M6 |

Nessun difetto residuo di sicurezza noto nei percorsi corretti in questa
sessione (ownership FD, reply capability, uaccess enumerate, PID).

## F. Decisioni richieste (bloccanti per chiudere M6)

1. **Contratto `PROCESS_SPAWN`**: sorgente immagine (path initrd vs buffer),
   argomenti, capability iniziali, atomicità/successo parziale, handle di
   ritorno, semantica exit code per il Supervisor. Alternative: (a) spawn da
   path initrd con grant espliciti (minima superficie, coerente col boot
   kernel attuale); (b) spawn da buffer user (generale, più validazione).
   Non implementabile senza ABI approvata.
2. **Bootstrap**: (a) allineare il codice ad ADR 0019 §9 (init→supervisor,
   richiede F.1); (b) emendare ADR 0019 §9 per accettare il boot diretto
   kernel→servizi (init resta solo sanity M5). Impatta `kernel.c`, initrd e
   la specifica service-lifecycle.
3. **Notifica terminazione processi → server user-space** (cleanup FD VFS,
   revoca risorse): endpoint di notifica kernel? polling? Serve contratto
   separato (già segnalato in ADR 0020).
4. **Input console**: meccanismo kernel-mediated per leggere input (nuova
   syscall o endpoint tipo console) — prerequisito shell reale.
5. **Canale driver persistente DevMgr**: come un driver ottiene un endpoint
   SEND a lungo termine distinto dalla reply one-shot (messaggio di
   registrazione canale dedicato?).
6. **Approvazione ADR 0020** (identità + reply): accettare formalmente
   quanto già implementato, con eventuale revisione dei §"Questioni non
   risolte" usando le decisioni F.1/F.3.

## G. Limitazioni

- **Intenzionali da specifica**: nessuna IOMMU/isolamento DMA, niente
  hotplug/MSI/MSI-X/SMP/networking/GUI (roadmap M6).
- **Differite esplicitamente**: probe/bind DevMgr, canale driver persistente,
  cleanup su terminazione client, backoff restart.
- **Non implementate**: `PROCESS_SPAWN`, shell interattiva, avvio VFS/shell
  nel boot, notifica IRQ ai driver via IPC.
- **Implementate ma non verificate end-to-end**: server VFS completo (mai
  avviato in QEMU finora), protocollo reply VFS/DevMgr con client reale
  (nessun client in repo), `acpi_find_table`.
- **Ambientali di questa sessione**: niente Clang/QEMU in locale (sandbox);
  evidenza QEMU solo via CI remota. Nessuna verifica su hardware fisico.

## H. Verdetto

**M6 NON COMPLETATA.**

Motivazione: sono stati corretti il build-breaker del kernel (F-00), il
fallimento CI preesistente in ioapic, e i difetti confermati F-01..F-16 nei
percorsi IPC/VFS/DevMgr/Supervisor/test/CI/documentazione, con CI verde
(build+host+QEMU) sul commit `a160ac8`. Restano però requisiti obbligatori
della roadmap M6 non soddisfatti o non verificati end-to-end: avvio reale
dei servizi tramite Supervisor (contratto spawn assente), bootstrap conforme
ad ADR 0019, shell funzionante, integrazione VFS nel boot, probe/bind driver.
Per il §13 del mandato, né la prima né la seconda classificazione sono
utilizzabili finché i test obbligatori di quei requisiti non esistono o non
sono eseguiti. Le decisioni F.1–F.6 sbloccano la chiusura.

## I. Continuazione di implementatione e verifica (2026-12-25)

Lo stato precedente è stato verificato su `bc1a185` ed è stato esteso nel
presente worktree con le correzioni seguenti, senza cambiare il perimetro degli
ADR approvati:

- il server VFS viene caricato dall'initrd e avviato dal kernel in entrambi i
  percorsi BIOS/QEMU test e boot normale;
- il test initrd kernel ora verifica l'avvio del server VFS;
- ACPI conserva e espone gli Interrupt Source Override MADT (source bus/GSI);
- I/O APIC risolve le linee tramite GSI e `gsi_base` invece di usare la sola
  posizione locale come GSI;
- la shell resta esplicitamente non implementata perché non esiste un
  console-read ABI approvato, e il Supervisor resta senza spawn reale perché
  il contratto `PROCESS_SPAWN` non è approvato.

Queste modifiche non rendono completo M6: spawn, shell interattiva, probe/bind
persistente, canale driver e bootstrap completamente governato da init restano
requisiti mancanti o bloccati da decisioni architetturali aperte.

## J. Stato Git e CI post-push (2026-12-25)

- Commit locale/remoto verificato: `cff1b80`
  è stato aggiornato come riferimento pubblicato sul branch
  `feature/m1-kernel-canary`; il worktree è pulito.
- GitHub Actions sul commit finale ha avviato due run:
  - `51850384356`: `RadishOS M1 verification — build, BIOS and UEFI`;
  - `51850384503`: `RadishOS M2–M4 CPU, scheduler and interrupt regression tests`.
- Entrambe risultano `status=completed`, `conclusion=action_required`;
  nessuna log evidence di esecuzione tecnica è disponibile, quindi lo stato
  finale CI è NON PASS/IN ATTESA DI AUTORIZZAZIONE e non è certificato verde.

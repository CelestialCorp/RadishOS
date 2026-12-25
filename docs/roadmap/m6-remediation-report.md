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

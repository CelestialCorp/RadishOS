# M1 — Build e primo boot

**Stato aggiornato al 2026-12-22:** la build modulare, T1–T4 BIOS e le verifiche ELF hanno evidenza PASS sul commit `23aa762160b02778ab3d810c7f523b7142fb2b12` (push 51023372494 e PR 51023380738). ADR 0012 ha chiuso la decisione Assembly. Il tentativo di aggiungere UEFI nel commit `086bc0bcf029283f4f2da94c022e2ad666db39b2` ha evidenziato un percorso OVMF errato: BIOS T3/T4 PASS, UEFI FAIL prima dell'avvio perché il file firmware non era trovato. Il fix ora cerca i nomi OVMF versionati e pinna i pacchetti host, ma il commit aggiornato non ha ancora evidenza CI. La baseline CPU è proposta in ADR 0017 e attende approvazione del fondatore. M1 NON è ancora chiusa.

## Obiettivo

Produrre un'immagine ibrida BIOS/UEFI avviabile tramite Limine e dimostrare
che il kernel x86-64 riceve il controllo, valida le informazioni di boot,
inizializza la diagnostica e termina i test QEMU con esiti deterministici.

## Perimetro

- Toolchain ufficiale LLVM/Clang/LLD 23.1.8 (ADR 0013).
- ELF64 x86-64 higher-half secondo il contratto approvato in docs/spec/boot-process.md e ADR 0008.
- Richieste Limine delimitate e base revision 6, secondo ADR 0007.
- Entry assembly con stack di proprietà del kernel e allineamento ABI.
- UART COM1 in polling, senza IRQ.
- ISO ibrida BIOS/UEFI; BIOS testato, UEFI in verifica CI con OVMF.
- Normalizzazione di bootloader info, HHDM, paging mode e memory map.
- Copia dei metadati in memoria statica kernel; nessun reclaim in M1.
- Diagnostica, panic, libk e build modulare.
- Test T1–T4; T5 appartiene a M2.

## Deliverable M1 introdotti

### Build
- `Makefile`, `config.mk`.
- `make/common.mk`, `toolchain.mk`, `kernel.mk`, `run.mk`, `test.mk`.

### Boot e informazioni
- `kernel/boot/limine_requests.c/h`.
- `kernel/boot/boot_info.c/h`.
- `kernel/boot/memory_map.c/h`.
- `include/kernel/types.h`, `error.h`, `limits.h`, `config.h`.

### Kernel e diagnostica
- `kernel/panic.c/h`.
- `kernel/debug/log.c/h`, `format.c/h`.
- Driver seriale in `kernel/drivers/serial`.
- Rilevamento opzionale framebuffer in `kernel/drivers/framebuffer` (nessun renderer).
- `libk/string.c/h`, `memory.c/h`, `assert.c/h`.

### Test e documentazione
- Test host delle primitive libk.
- Verifica ELF delle richieste Limine.
- Guide build, QEMU e testing.

## Fuori perimetro

GDT/TSS/IDT proprie, eccezioni, interrupt controller e timer appartengono a
M2. PMM/VMM e allocatori appartengono a M3. Processi e user space appartengono
alle milestone successive. M1 non abilita interrupt e non restituisce memoria
reclaimable del bootloader.

## Criteri di accettazione

1. ELF64 x86-64, entry higher-half, richieste Limine presenti e nessun segmento LOAD RWX.
2. Archivio Limine verificato tramite SHA-256 prima dell'uso.
3. ISO con componenti BIOS e UEFI; entrambi i percorsi devono essere verificati prima di dichiarare supporto di boot doppio.
4. T3: boot QEMU positivo, marker seriale e exit status host deterministico.
5. T4: errore intenzionale rilevato con marker e exit status distinti.
6. Boot info essenziale validato e memory map copiata in strutture kernel senza mantenere puntatori alle risposte.
7. Nessun reclaim di memoria bootloader finché GDT e dipendenze non sono state rese kernel-owned.
8. Build modulare e primitive libk coperte da test host.
9. Log, versioni e hash degli artefatti conservati come evidenza CI.

## Questioni M1 ancora aperte

- Approvazione del contratto CPU proposto x86-64-v1 e del modello QEMU `qemu64` (ADR 0017).
- PASS CI UEFI con OVMF sul commit aggiornato; le run sul commit `086bc0b` hanno fallito perché il percorso OVMF era errato.
- Verifica che il pin esatto dei pacchetti host sia installabile nel runner Ubuntu 24.04; runner e repository apt non sono snapshot immutabili.
- Autoreview finale e verifica delle conversazioni PR. La review indipendente esterna è raccomandata per modifiche architetturali ma non è un gate obbligatorio secondo ADR 0015.

## Evidenze CI aggiornate — 2026-12-22

Commit: `23aa762160b02778ab3d810c7f523b7142fb2b12`.

- Push run [51023372494](https://github.com/CelestialCorp/RadishOS/actions/runs/51023372494): SUCCESS.
- PR run [51023380738](https://github.com/CelestialCorp/RadishOS/actions/runs/51023380738): SUCCESS.
- Il workflow esegue T1/T2, build kernel M1, verify-boot, verify-boot-negative, test-libk e T3/T4 QEMU.
- UEFI non è testata dal workflow corrente.

## Evidenze Blocco 4 (storiche)

Commit testato: `862f0158539b2e3c3fb78fe35f386e124cd7da02`.

- Push run [50770662427](https://github.com/CelestialCorp/RadishOS/actions/runs/50770662427): SUCCESS.
- PR run [50770669616](https://github.com/CelestialCorp/RadishOS/actions/runs/50770669616): SUCCESS.
- Artifact [radishos-m1-boot-evidence](https://github.com/CelestialCorp/RadishOS/actions/runs/50770662427/artifacts/17424396657).
- T1, T2, T3 BIOS/QEMU e T4: PASS.
- Boot UEFI non testato.
- La CI resta informativa e non è uno status check obbligatorio per main.

## Blocco 5 — stato

Implementati nel branch `feature/m1-kernel-canary`:
- Makefile suddiviso in configurazione e frammenti make;
- richieste Limine C con delimitatori di sezione;
- validazione di paging mode 4-level, HHDM e memory map;
- copia limitata della memory map in array statico, con controlli di capacità e overflow;
- copia dei dati testuali bootloader in buffer kernel;
- seriale spostata nel driver bootstrap dedicato;
- rilevamento framebuffer opzionale, senza rendering;
- log, formatter numerico, panic e primitive libk;
- test host string/memoria;
- aggiornamento guide e documentazione.

**Verifica CI aggiornata:** il workflow sul commit `23aa762160b02778ab3d810c7f523b7142fb2b12` ha completato con successo sia la run push 51023372494 sia la run pull_request 51023380738. La pipeline include canary T1/T2, kernel M1, verifiche ELF/Limine, test host libk e T3/T4 QEMU. Questo chiude la verifica CI del blocco 5; non chiude i gate UEFI, CPU, ADR Assembly e review indipendente elencati sopra.


## Aggiornamento correzioni M1 — 22 dicembre 2026

### UEFI e toolchain host

Le run 51026485206 (push) e 51026496341 (PR), sul commit `086bc0bcf029283f4f2da94c022e2ad666db39b2`, hanno completato con:
- T3 BIOS: PASS, exit 33 e marker `RADISHOS:BOOT:PASS`.
- T4 BIOS: PASS, exit 35 e marker `RADISHOS:BOOT:FAIL:INJECTED`.
- UEFI: FAIL prima dell'avvio perché lo script cercava `/usr/share/OVMF/OVMF_CODE.fd`, mentre il pacchetto OVMF installato non forniva quel nome.

Correzioni pubblicate sul branch:
- discovery dell'immagine OVMF nei percorsi standard e nei nomi `OVMF_CODE*.fd`, mantenendo la possibilità di override esplicito tramite `OVMF_CODE`;
- pin del pacchetto OVMF e dei pacchetti host GCC, NASM, mtools, xorriso e QEMU in `toolchain/versions.mk`;
- modello CPU QEMU esplicito `qemu64` per BIOS e UEFI;
- compilazione C con `-march=x86-64` oltre a `-mgeneral-regs-only`.

Ultimo commit pubblicato in questo aggiornamento: `68afea2c11a7bad258820d8f4c8acdeac51e989d`. Le modifiche via API GitHub non hanno ancora restituito una nuova run CI associata a questo commit; non attribuire PASS UEFI né PASS complessivo al nuovo stato finché una run completa non termina.

### CPU

ADR 0017 propone x86-64-v1, paging a quattro livelli, nessun uso FPU/SIMD nel kernel M1, NX facoltativo in M1 e QEMU `qemu64`. La proposta è esplicitamente Proposed: ADR 0002 resta Accepted solo per la piattaforma x86-64. Il gate CPU non è chiuso fino all'approvazione del fondatore.

### Review

ADR 0015 non richiede una review indipendente obbligatoria quando il fondatore è l'unico maintainer. Richiede comunque autoreview e verifica del diff/test/conversazioni. Non si dichiara una review esterna Gemini/Perplexity sul commit finale: non è stata ricevuta una nuova revisione verificabile. Questa assenza non è un gate formale di M1.

### Stato complessivo

M1 resta **NON COMPLETATA** finché:
1. il fondatore non approva o modifica ADR 0017;
2. la CI sul commit finale non dimostra T1/T2, build/ELF, test host, T3/T4 BIOS e T3 UEFI tutti PASS, con log e artefatti conservati;
3. l'autoreview finale e il controllo della PR non risultano documentati.

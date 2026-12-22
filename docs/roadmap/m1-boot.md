# M1 — Build e primo boot

**Stato aggiornato al 2026-12-22:** CI completa PASS sul commit `3ee032cc3c91d5ab05bbc20a5245db45d3461d3b`: push run 51031023831 e PR run 51031038875. T1/T2, build kernel M1, verifiche ELF, test host libk, T3/T4 BIOS e T3 UEFI/OVMF sono tutti PASS. L'artefatto `radishos-m1-boot-evidence` (ID 17535572541) contiene ELF, ISO, log seriali e variabili OVMF. ADR 0012 ha chiuso la decisione Assembly. M1 resta aperta soltanto per l'approvazione esplicita della baseline CPU proposta in ADR 0017 e per la chiusura formale della PR/autoreview.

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
- ISO ibrida BIOS/UEFI; entrambi i percorsi verificati in CI con QEMU e OVMF.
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

- Approvazione del contratto CPU proposto x86-64-v1, paging a quattro livelli, policy NX e modello QEMU `qemu64` (ADR 0017).
- Autoreview finale del diff e aggiornamento della descrizione PR con evidenze correnti; nessuna review esterna è registrata. ADR 0015 non richiede approvazione indipendente obbligatoria se il fondatore è l'unico maintainer.
- Limite di riproducibilità: runner Ubuntu 24.04 e repository apt non sono snapshot immutabili, anche se le versioni dei pacchetti sono fissate e registrate.

## Evidenze CI aggiornate — 2026-12-22

Commit: `3ee032cc3c91d5ab05bbc20a5245db45d3461d3b`.

- Push run [51031023831](https://github.com/CelestialCorp/RadishOS/actions/runs/51031023831): SUCCESS.
- PR run [51031038875](https://github.com/CelestialCorp/RadishOS/actions/runs/51031038875): SUCCESS.
- Il workflow esegue T1/T2, build kernel M1, verifiche ELF positive/negative, test host libk, T3/T4 BIOS e T3 UEFI con OVMF.
- Artefatto [radishos-m1-boot-evidence](https://github.com/CelestialCorp/RadishOS/actions/runs/51031023831/artifacts/17535572541), digest SHA-256 `624d093296527fd8a2422603dd8262e7000f7b6ed2cc1e110fa325ea12bf914f`.
- UEFI log conferma firmware OVMF_CODE_4M/OVMF_VARS_4M, modello `qemu64`, ingresso nel kernel e marker `RADISHOS:BOOT:PASS` con exit 33.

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

**Verifica CI aggiornata:** il workflow sul commit `3ee032cc3c91d5ab05bbc20a5245db45d3461d3b` ha completato con successo sia la run push 51031023831 sia la run pull_request 51031038875. La pipeline include canary T1/T2, kernel M1, verifiche ELF/Limine, test host libk, T3/T4 BIOS e T3 UEFI/OVMF. La verifica tecnica di boot M1 è verde; resta l'approvazione del contratto CPU e la chiusura formale PR.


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

Nota storica: al momento di questa prima correzione il commit `68afea2c11a7bad258820d8f4c8acdeac51e989d` non aveva ancora una nuova run CI. La verifica successiva è stata completata con PASS sul commit `3ee032cc3c91d5ab05bbc20a5245db45d3461d3b`, come documentato nella sezione Evidenze CI aggiornate.

### CPU

ADR 0017 propone x86-64-v1, paging a quattro livelli, nessun uso FPU/SIMD nel kernel M1, NX facoltativo in M1 e QEMU `qemu64`. La proposta è esplicitamente Proposed: ADR 0002 resta Accepted solo per la piattaforma x86-64. Il gate CPU non è chiuso fino all'approvazione del fondatore.

### Review

ADR 0015 non richiede una review indipendente obbligatoria quando il fondatore è l'unico maintainer. Richiede comunque autoreview e verifica del diff/test/conversazioni. Non si dichiara una review esterna Gemini/Perplexity sul commit finale: non è stata ricevuta una nuova revisione verificabile. Questa assenza non è un gate formale di M1.

### Stato complessivo

M1 resta **NON COMPLETATA** finché il fondatore non approva o modifica ADR 0017. La condizione CI è stata soddisfatta sul commit `3ee032cc3c91d5ab05bbc20a5245db45d3461d3b`; resta da registrare l'autoreview M1 nella descrizione della PR. La review indipendente esterna non è obbligatoria secondo ADR 0015.


## Chiusura tecnica CI M1 — 22 dicembre 2026

La pipeline push e pull_request sul commit `3ee032cc3c91d5ab05bbc20a5245db45d3461d3b` è verde. Il test UEFI non è uno stub: QEMU ha avviato OVMF con la coppia CODE/VARS 4 MiB e il firmware ha caricato il CD-ROM UEFI fino all'ingresso del kernel RadishOS. Il kernel ha validato boot info e memory map e ha prodotto il marker positivo. Il log BIOS positivo, il log BIOS negativo e il log UEFI sono inclusi nell'artefatto CI.

Il test smoke locale con QEMU fittizio era soltanto un controllo dell'harness e non viene usato come evidenza di boot. L'evidenza valida è la CI reale descritta sopra.

### Stato formale

- **Implementazione M1:** completata per il perimetro di boot/diagnostica/test definito in questa roadmap.
- **Verifica automatica M1:** PASS su push e pull_request per il commit indicato.
- **Decisione CPU:** ancora Proposed in ADR 0017; richiede approvazione del fondatore.
- **PR #1:** aperta Draft, non mergiata; la descrizione deve essere aggiornata e l'autore deve completare l'autoreview finale.
- **Main:** non modificato direttamente e nessun merge eseguito.

M1 non può essere marcata formalmente 100% completa finché il fondatore non approva o modifica ADR 0017 e la PR non è aggiornata con il risultato dell'autoreview. La review indipendente Gemini/Perplexity non è un gate obbligatorio secondo ADR 0015 e non viene dichiarata come eseguita.

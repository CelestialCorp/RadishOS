# M1 — Build e primo boot

**Stato aggiornato al 2026-12-22:** build modulare M1 e test T1–T4 verificati sul commit `23aa762160b02778ab3d810c7f523b7142fb2b12` nelle run push/PR 51023372494 e 51023380738. M1 NON è ancora chiusa: restano da risolvere il contratto CPU minimo, il boot UEFI, la decisione documentata sulla sintassi Assembly e la revisione tecnica indipendente. La verifica BIOS non equivale a verifica UEFI.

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
- ISO ibrida BIOS/UEFI; boot BIOS testato, UEFI da verificare.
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

- Definire e testare il minimo modello CPU, le feature CPUID, NX e il QEMU CPU model normativo.
- Versione e pacchetti host QEMU/xorriso/nasm/mtools: runner Ubuntu non immutabile.
- Boot UEFI verificato con firmware QEMU.
- Review tecnica indipendente delle interfacce e della struttura M1.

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

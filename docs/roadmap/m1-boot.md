# M1 — Build e primo boot

**Stato:** Blocco 4 T1–T4 superato sul commit 862f0158539b2e3c3fb78fe35f386e124cd7da02. Blocco 5 implementato sul branch di lavoro; la nuova verifica CI è in corso. M1 resta aperta fino a verifica del nuovo kernel modulare, prova UEFI e completamento dei criteri M1 ancora non soddisfatti.

## Obiettivo

Produrre un'immagine ibrida BIOS/UEFI avviabile tramite Limine e dimostrare
che il kernel x86-64 riceve il controllo, valida le informazioni di boot,
inizializza la diagnostica e termina i test QEMU con esiti deterministici.

## Perimetro

- Toolchain LLVM/Clang + LLD, con versione candidata distinta dal pin ufficiale finché non approvata.
- ELF64 x86-64 higher-half secondo la proposta in docs/spec/boot-process.md.
- Richieste Limine delimitate e base revision 6, ancora proposta.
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

## Questioni ancora proposte

- Approvazione formale della base revision 6 e del commit di protocollo in toolchain/versions.mk.
- Approvazione del layout kernel higher-half non rilocabile.
- Approvazione della versione LLVM/Clang/LLD 23.1.8.
- Versione e pacchetti host QEMU/xorriso/nasm/mtools: runner Ubuntu non immutabile.
- Boot UEFI verificato con firmware QEMU.
- Conferma indipendente delle interfacce e della struttura M1.

## Evidenze Blocco 4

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

**Verifica in corso:** il nuovo workflow deve dimostrare che canary, kernel M1,
verifica dei simboli Limine, test host libk e T1–T4 continuano a passare dopo
la riorganizzazione. Non si dichiara PASS prima dei log della run corrente.

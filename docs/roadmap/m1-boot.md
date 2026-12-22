# M1 — Build e primo boot

**Stato: COMPLETATA — 2026-12-22.** Il perimetro M1 definito in questa roadmap è implementato e verificato. La baseline CPU è stata approvata in ADR 0017. Sul commit di accettazione `04812ac197057df5b8116fb2e30bb7381c014191` sono passate entrambe le pipeline GitHub Actions: push run [51044827163](https://github.com/CelestialCorp/RadishOS/actions/runs/51044827163) e pull_request run [51044830209](https://github.com/CelestialCorp/RadishOS/actions/runs/51044830209). Questa dichiarazione riguarda il perimetro M1 qui sotto, non l'intero sistema operativo né il supporto a hardware fisico non testato.

## Obiettivo

Produrre un'immagine ibrida BIOS/UEFI avviabile tramite Limine e dimostrare che il kernel x86-64 riceve il controllo, valida le informazioni di boot, inizializza la diagnostica e termina i test QEMU con esiti deterministici.

## Perimetro

- Toolchain ufficiale LLVM/Clang/LLD 23.1.8 (ADR 0013).
- ELF64 x86-64 higher-half secondo il contratto approvato in `docs/spec/boot-process.md` e ADR 0008.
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
- ADR 0017 con baseline CPU approvata.

## Criteri di accettazione e risultato

1. ELF64 x86-64, entry higher-half, richieste Limine presenti e nessun segmento LOAD RWX — **PASS**.
2. Archivio Limine verificato tramite SHA-256 prima dell'uso — **PASS**.
3. ISO con componenti BIOS e UEFI — **PASS**, entrambi i percorsi provati in QEMU/OVMF.
4. T3: boot QEMU positivo, marker seriale e exit status host deterministico — **PASS**, exit 33 e marker `RADISHOS:BOOT:PASS`.
5. T4: errore intenzionale rilevato con marker e exit status distinti — **PASS**, exit 35 e marker `RADISHOS:BOOT:FAIL:INJECTED`.
6. Boot info essenziale validato e memory map copiata in strutture kernel senza mantenere puntatori alle risposte — **PASS**.
7. Nessun reclaim di memoria bootloader in M1 — **PASS**, mantenuto come vincolo.
8. Build modulare e primitive libk coperte da test host — **PASS**.
9. Log, versioni e hash degli artefatti conservati come evidenza CI — **PASS**.

## Decisioni architetturali chiuse

- ADR 0012: sintassi assembly.
- ADR 0013: toolchain LLVM/Clang/LLD 23.1.8.
- ADR 0017: baseline x86-64-v1, long mode con PAE/MSR necessari, paging a quattro livelli, nessuna istruzione FPU/SIMD nel kernel M1, NX facoltativo in M1 e modello QEMU `qemu64`.
- Nessun gate architetturale M1 resta aperto.

## Evidenze CI finali — 2026-12-22

Commit verificato: `04812ac197057df5b8116fb2e30bb7381c014191`.

- Push run [51044827163](https://github.com/CelestialCorp/RadishOS/actions/runs/51044827163): **SUCCESS**.
- Pull request run [51044830209](https://github.com/CelestialCorp/RadishOS/actions/runs/51044830209): **SUCCESS**.
- In entrambe le run sono PASS: installazione delle dipendenze fissate, verifica toolchain, controlli script/struttura, formattazione, build, verifiche ELF positive e negative, test host libk, T1/T2, T3/T4 BIOS e T3 UEFI/OVMF.
- Push artifact [radishos-m1-boot-evidence](https://github.com/CelestialCorp/RadishOS/actions/runs/51044827163/artifacts/17541800437), digest SHA-256 `6a8224173e3dbe7996b4e2ee597ab82643ff47f3a809322a6d630c9eacf52dd4`.
- PR artifact [radishos-m1-boot-evidence](https://github.com/CelestialCorp/RadishOS/actions/runs/51044830209/artifacts/17540861865), digest SHA-256 `0b70fdae995febdcbd0962382e770685c561dd40fac363f20c99b77f6cbc2bbd`.
- L'artefatto push contiene `kernel.elf`, `kernel-boot.elf`, `kernel-test.elf`, `kernel-negative.elf`, ISO positive/negative, log BIOS positivo/negativo, log UEFI e `OVMF_VARS.fd`.
- Log seriale BIOS positivo: marker PASS, exit 33.
- Log seriale BIOS negativo: marker FAIL:INJECTED, exit 35.
- Log UEFI: OVMF CODE/VARS 4 MiB, CPU `qemu64`, marker positivo e exit 33.

## Limiti espliciti — non sono difetti M1

GDT/TSS/IDT proprie, eccezioni, interrupt controller e timer appartengono a M2. PMM/VMM e allocatori appartengono a M3. Processi e user space appartengono alle milestone successive. M1 non abilita interrupt e non restituisce memoria reclaimable del bootloader. QEMU/OVMF non certifica il funzionamento su hardware fisico. Il runner Ubuntu 24.04 e i repository apt non sono snapshot immutabili, anche se le versioni dei pacchetti sono fissate e registrate.

## Review e governance

L'autoreview M1 è stata effettuata tramite controllo del perimetro, diff, test ed evidenze CI. Non viene dichiarata una review esterna Gemini/Perplexity sul commit finale: non è presente una nuova revisione verificabile. Secondo ADR 0015, la review indipendente non è un gate obbligatorio quando il fondatore è l'unico maintainer.

## Stato repository

- Branch di lavoro: `feature/m1-kernel-canary`.
- PR #1: resta Draft e non mergiata.
- `main`: nessuna modifica diretta e nessun merge eseguito.
- La chiusura M1 non autorizza automaticamente il merge: la PR e la protezione di `main` restano sotto il controllo del fondatore.

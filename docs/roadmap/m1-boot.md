# M1 — Build e primo boot

**Stato:** Blocco 4 implementato; T1–T4 superati nella CI sul commit 862f0158539b2e3c3fb78fe35f386e124cd7da02. M1 resta in corso: le scelte Limine/base revision e layout higher-half sono ancora Proposed e i successivi deliverable M1 devono essere valutati separatamente.

## Obiettivo

Produrre un'immagine ibrida BIOS/UEFI avviabile tramite Limine e dimostrare che il kernel x86-64 riceve il controllo, inizializza la diagnostica seriale e termina il test QEMU con un esito host-side deterministico.

## Perimetro

- Toolchain LLVM/Clang + LLD, con versione candidata distinta dal pin ufficiale finché non approvata.
- ELF64 x86-64 collegato nella higher half secondo la proposta descritta in docs/spec/boot-process.md.
- Richieste Limine delimitate e base revision 6, proposta da verificare/approvare.
- Entry assembly con stack di proprietà del kernel e allineamento ABI prima della chiamata C.
- UART COM1 in polling, senza IRQ.
- Immagine ISO ibrida BIOS/UEFI generata con Limine.
- Test QEMU positivo T3 e controllo negativo T4.

## Fuori perimetro

GDT/TSS/IDT proprie, eccezioni, interrupt controller, timer, paging manager, allocatori, processi e user space appartengono alle milestone successive. M1 non abilita interrupt e non restituisce memoria reclaimable del bootloader.

## Deliverable

- boot/linker/limine-kernel.ld
- boot/limine/limine.conf
- kernel/boot/entry.S
- kernel/boot/limine_requests.S
- kernel/debug/serial.c e serial.h
- kernel/kernel.c
- tools/build-boot-image.sh
- tools/qemu-boot-test.sh
- workflow CI con T3/T4.

## Criteri di accettazione

1. Il kernel è ELF64 x86-64, entry higher-half, con richieste Limine presenti e senza segmenti LOAD RWX.
2. L'archivio Limine è verificato tramite SHA-256 prima dell'uso.
3. L'ISO contiene i componenti BIOS e UEFI richiesti e la configurazione punta al kernel corretto.
4. T3: QEMU avvia il kernel, il log seriale contiene RADISHOS:BOOT:PASS e isa-debug-exit restituisce il codice atteso.
5. T4: una build di test con errore intenzionalmente iniettato produce il marker negativo e un exit code distinto; questo verifica il rilevamento dei fallimenti da parte dell'harness, non simula un bug interno del bootloader.
6. I log QEMU, le versioni e gli hash degli artefatti vengono conservati come evidenza CI.

## Questioni ancora proposte

- Approvazione formale della base revision 6 e del commit di protocollo registrato in toolchain/versions.mk.
- Approvazione del layout kernel higher-half non rilocabile.
- Versione e pacchetti host QEMU/xorriso/nasm/mtools del runner: la baseline iniziale è registrata ma l'immagine runner non è immutabile.


## Evidenze CI — Blocco 4 (21 dicembre 2026)

**Commit testato:** 862f0158539b2e3c3fb78fe35f386e124cd7da02

**GitHub Actions:**
- Push run 50770662427 — SUCCESS.
- Pull request run 50770669616 — SUCCESS.
- Artifact: radishos-m1-boot-evidence, ID 17424396657, retention 30 giorni.

**Risultati verificati dai log:**
- T1 positivo: ELF canary verificato.
- T1 negativo: entry point errato rifiutato.
- T2: due build pulite identiche, SHA-256 8b189dadb07187b64e0e6b727fc9b642ff7bb9cb60ca36a0867e0ff1d1bea4b0.
- ELF M1: ELF64 x86-64, entry higher-half, sezione .limine_requests presente, segmenti LOAD senza combinazione RWX.
- Archivio Limine v12.12.0: SHA-256 verificato prima dell'estrazione.
- ISO di test generata e installazione degli stadi BIOS completata.
- T3 BIOS/QEMU: PASS, exit status host 33 e marker RADISHOS:BOOT:PASS.
- T4 controllo negativo: PASS, exit status host 35 e marker RADISHOS:BOOT:FAIL:INJECTED.

**Hash ISO:**
- positiva: 70367d98656477125f807c0066adc845d7d013cf98f96f73c565e760f74df0a8.
- negativa: 4f3444932fe4fe6e9f8d43bde99dc4cf10b5205fd963ba9da95554dde58070b5.

**Ambiente osservato:** Clang/LLD 23.1.8; binutils 2.42; GNU Make 4.3; Limine 12.12.0; QEMU 8.2.2; xorriso 1.5.6; NASM 2.16.01; mtools 4.0.43.

**Limiti:** QEMU ha verificato il percorso BIOS; la presenza dei componenti UEFI nell'ISO ibrida non equivale a una prova di boot UEFI. T4 verifica il rilevamento di un errore intenzionalmente iniettato nel kernel di test, non il rifiuto di un protocollo malformato da parte di Limine. La CI è ancora informativa e non è stata resa status check obbligatorio per main.

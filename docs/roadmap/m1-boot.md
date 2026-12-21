# M1 — Build e primo boot

**Stato:** in corso. M1 non è completata finché il boot positivo non è ripetibile e verificato in QEMU.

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

# Test M1 e M2

## Verifiche automatizzate

    make verify
    make verify-negative
    make boot-kernel verify-boot
    make test-libk
    make qemu-test

- T1 controlla il canary freestanding e il suo entry point.
- T2 confronta due build pulite del canary.
- T3 avvia l'immagine in QEMU e controlla il marker seriale sia in BIOS sia in UEFI/OVMF; il modello CPU è qemu64.
- T4 verifica che l'harness riconosca l'errore intenzionale del kernel test.
- I test host coprono le primitive stringa, memoria e formattazione.

## Gate M2

make qemu-test compila e verifica i kernel M2 e avvia i seguenti casi:

- CPU info: vendor, brand, family/model/stepping, larghezze indirizzi e feature obbligatorie.
- GDT/TSS/IDT: SGDT/SIDT/STR, selettori, descrittore TSS, stack IST e gate IDT.
- PIC legacy: offset 0x20/0x28 e maschere tutte disabilitate.
- T5: int3 controllato, frame verificato e ripresa.
- #UD controllato: ud2 armato, frame verificato, RIP avanzato di due byte e ripresa.
- #UD non armato: panic fatale verificato tramite marker seriale e timeout guest atteso.
- Local APIC: mapping xAPIC UC, PIT channel-2 calibration, timer periodico, almeno tre tick e EOI.
- BIOS e UEFI/OVMF: tutti i marker M2 positivi devono comparire in entrambi i log.

## IPC receive remediation

- I test di coda/ricezione riservata sono kernel unit test, ma vengono eseguiti nel kernel QEMU; non sono host tests.
- I test di identità mittente, errori dei puntatori, buffer insufficiente, conservazione del messaggio e capability transfer sono QEMU integration test con processi Ring 3.
- Il test host non simula syscall IPC o `copy_to_user`; non va conteggiato come prova per questi comportamenti.

Il workflow dedicato [.github/workflows/tests.yml](../../.github/workflows/tests.yml) ripete i test M2 su push e pull request e carica gli artefatti.

## Debug GDB

    make debug

QEMU si ferma prima della prima istruzione e apre il remote stub GDB sulla porta 1234. Per verificare che il listener si avvii:

    bash tools/debug-smoke-test.sh

Il test smoke apre la porta in locale e termina QEMU; non sostituisce una sessione interattiva GDB.

## Evidenze

La roadmap [M2 CPU e interrupt](../roadmap/m2-cpu-interrupts.md) contiene i run ID, i digest degli artefatti e i marker verificati. I test QEMU/OVMF certificano soltanto i modelli emulati, non hardware fisico.

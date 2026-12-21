# Build e avvio QEMU

## Prerequisiti

La CI installa Clang/LLD candidati, GNU binutils/Make, QEMU x86-64, xorriso, NASM, mtools e gli strumenti host richiesti da Limine.

## Comandi

```bash
make clean
make all verify
make boot-kernel verify-boot

make boot-kernel
make boot-image

make qemu-test
```

Gli artefatti vengono creati sotto build/ e non devono essere versionati.

## Interpretazione

- make boot-kernel produce build/kernel-boot.elf.
- make boot-image produce build/radishos.iso.
- make qemu-test crea due ISO di test, avvia QEMU e verifica log seriali ed exit code.
- Il test negativo inietta deliberatamente un errore nel kernel di test. Dimostra che l'harness distingue PASS da FAIL; non dimostra che Limine rifiuti ogni kernel malformato.

Il kernel stampa bootloader, modalità paging, offset HHDM, numero di regioni e memoria usable copiata in strutture statiche kernel. QEMU usa il dispositivo isa-debug-exit solo nelle build di test. Il kernel destinato al normale avvio non scrive su quella porta.


## Ultima verifica CI

Il 21 dicembre 2026, sul commit 862f0158539b2e3c3fb78fe35f386e124cd7da02, T1, T2, T3 e T4 hanno superato le run push 50770662427 e pull_request 50770669616. I log e gli artefatti sono conservati nell'artifact GitHub Actions radishos-m1-boot-evidence (ID 17424396657).

T3 ha verificato il boot BIOS in QEMU. L'ISO generata contiene anche il percorso UEFI, ma non è stata ancora eseguita una prova QEMU con firmware UEFI. Il controllo T4 usa un errore intenzionalmente iniettato e non rappresenta una prova di rifiuto del bootloader.

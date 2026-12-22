# Build e avvio QEMU

## Prerequisiti

La CI installa versioni fissate di Clang/LLD 23.1.8, GNU binutils/Make, GCC, NASM, mtools, xorriso, QEMU x86-64 e OVMF su Ubuntu 24.04. Il runner e i repository apt restano dipendenze esterne non immutabili.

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
- make qemu-test crea due ISO di test, verifica T3/T4 BIOS e T3 UEFI tramite la coppia OVMF CODE/VARS 4 MiB; usa il modello CPU qemu64 e verifica log seriali ed exit code.
- Il test negativo inietta deliberatamente un errore nel kernel di test. Dimostra che l'harness distingue PASS da FAIL; non dimostra che Limine rifiuti ogni kernel malformato. Il test UEFI verifica il boot emulato con OVMF, non certifica firmware o hardware fisici.

Il kernel stampa bootloader, modalità paging, offset HHDM, numero di regioni e memoria usable copiata in strutture statiche kernel. QEMU usa il dispositivo isa-debug-exit solo nelle build di test. Il kernel destinato al normale avvio non scrive su quella porta.


## Ultima verifica CI

Il 22 dicembre 2026, sul commit `3ee032cc3c91d5ab05bbc20a5245db45d3461d3b`, T1/T2, verifiche ELF, test host libk, T3/T4 BIOS e T3 UEFI hanno superato entrambe le run: push `51031023831` e pull_request `51031038875`. L'artefatto `radishos-m1-boot-evidence` (ID `17535572541`) contiene kernel ELF, ISO, log seriali BIOS/UEFI e copia delle variabili OVMF.

Il controllo T4 usa un errore intenzionalmente iniettato e non rappresenta una prova di rifiuto del bootloader.

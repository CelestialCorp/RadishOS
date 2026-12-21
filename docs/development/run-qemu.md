# Build e avvio QEMU

## Prerequisiti

La CI installa Clang/LLD candidati, GNU binutils/Make, QEMU x86-64, xorriso, NASM, mtools e gli strumenti host richiesti da Limine.

## Comandi

```bash
make clean
make all verify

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

QEMU usa il dispositivo isa-debug-exit solo nelle build di test. Il kernel destinato al normale avvio non scrive su quella porta.

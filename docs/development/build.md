# Build RadishOS

## Struttura della build

Il Makefile principale include configurazione e frammenti modulari:

- `config.mk`: toolchain, target, flag e directory di build.
- `make/common.mk`: regole condivise e pulizia.
- `make/toolchain.mk`: informazioni e verifica della toolchain.
- `make/kernel.mk`: canary T1/T2 e kernel M1.
- `make/run.mk`: generazione ISO e avvio QEMU.
- `make/test.mk`: test negativi, riproducibilità e test host libk.

La toolchain LLVM/Clang + LLD è approvata. LLVM/Clang/LLD 23.1.8 è il
pin ufficiale iniziale (ADR 0013), con versioni esatte dei pacchetti Ubuntu
registrate in `toolchain/versions.mk`. Anche GCC, NASM, mtools, xorriso, QEMU e OVMF hanno versioni di pacchetto fissate. L'immagine del runner hosted e gli snapshot dei repository apt non sono immutabili; la CI registra le versioni effettivamente installate.

## Compilazione e verifiche

```sh
make clean
make check-toolchain
make all verify
make boot-kernel verify-boot
make test
make test-libk
make boot-image
make qemu-test
```

`make` costruisce il canary freestanding T1/T2 in `build/kernel.elf`.
`make boot-kernel` costruisce il kernel M1 in `build/kernel-boot.elf`.
`make boot-image` crea l'ISO standard. `make qemu-test` crea le ISO positive
e negative, quindi esegue T3/T4 in BIOS e il boot positivo UEFI tramite OVMF.
I test QEMU usano esplicitamente il modello CPU `qemu64`; il percorso UEFI
usa la coppia OVMF `OVMF_CODE_4M.fd`/`OVMF_VARS_4M.fd` del pacchetto Ubuntu; per override personalizzati richiede entrambi i percorsi `OVMF_CODE` e `OVMF_VARS`.

## T1/T2

`verify` controlla formato ELF, architettura, entry point e permessi LOAD.
`verify-negative` altera il linker script del solo canary e verifica che
l'entry point errato venga rifiutato.
`reproducible` esegue due build pulite e confronta SHA-256 e byte.

## Test host libk

`test-libk` compila le primitive freestanding string/memoria con il compilatore
host e le esegue come test isolato. Non collega la libc al kernel.

T5 non è implementato in M1: dipende da IDT ed eccezioni M2.

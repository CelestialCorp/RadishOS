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

## Ambiente di sviluppo Debian 13

Debian 13 (trixie) è supportato per lo sviluppo locale con le seguenti versioni:

| Componente | Versione Debian 13 |
|---|---|
| Clang | 19.1.7 |
| LLD | 19.1.7 |
| Binutils | 2.44 |
| GNU Make | 4.4.1 |
| GCC | 14.2.0 |
| NASM | 2.16.03 |
| QEMU | 10.0.13 |
| Mtools | 4.0.48 |
| xorriso | 1.5.6 |
| OVMF | 2025.02 |

Percorsi UEFI:
- `/usr/share/OVMF/OVMF_CODE_4M.fd`
- `/usr/share/OVMF/OVMF_VARS_4M.fd`

`tools/check-toolchain.sh` accetta due modalità tramite `RADISHOS_TOOLCHAIN_MODE`:

- `official` (default, obbligatoria per release e CI): accetta solo il pin LLVM 23.1.8.
- `dev`: accetta anche LLVM 19.1.7 (`DEBIAN_13_LLVM_VERSION` in `toolchain/versions.mk`).

Quando `CLANG` e `LLD` sono sovrascritti entrambi dalla command line, Make seleziona
la modalità `dev`; `RADISHOS_TOOLCHAIN_MODE=official` forza comunque il rifiuto
di LLVM 19. Per sviluppare su Debian 13:

```sh
make CLANG=clang-19 LLD=ld.lld-19 check-toolchain
make CLANG=clang-19 LLD=ld.lld-19 all verify
make CLANG=clang-19 LLD=ld.lld-19 boot-kernel verify-boot
make CLANG=clang-19 LLD=ld.lld-19 test
make CLANG=clang-19 LLD=ld.lld-19 boot-image
```

Ogni build passa il controllo toolchain prima di creare `build/`. CI imposta
esplicitamente `official`; i comandi di release devono fare lo stesso. La CI
ufficiale usa Ubuntu 24.04 con il pin LLVM 23.1.8 e rifiuta LLVM 19.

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

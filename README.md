# RadishOS

RadishOS è un progetto di sistema operativo sperimentale per x86-64.

## Stato del progetto

È stata avviata la milestone M1 con un primo canary freestanding del kernel.
La pipeline produce un ELF64 x86-64 usando Clang e LLD; il target non è ancora
avviabile e non include ancora il protocollo Limine.

## Build

Prerequisiti e istruzioni: [docs/development/build.md](docs/development/build.md).

```sh
make
make verify
```

- Documentazione: `docs/`
- Codice iniziale del kernel: `kernel/`
- Script linker: `boot/linker/`
- Informazioni toolchain: `toolchain/README.md`

La versione ufficiale di LLVM/Clang/LLD resta da fissare esplicitamente.

## Contributi e sicurezza

Consulta [AGENTS.md](AGENTS.md). Le guide di contributo e sicurezza verranno
aggiunte quando saranno definite.

# Build del kernel canary

## Prerequisiti

- Clang
- LLD (ld.lld)
- GNU Make
- GNU readelf

La versione ufficiale della toolchain deve ancora essere fissata; vedere
[toolchain/README.md](../../toolchain/README.md).

## Compilazione

Dalla root del repository:

```sh
make clean
make
make verify
```

L'artefatto generato è `build/kernel.elf`. La directory `build/` è locale e
non deve essere versionata.

È possibile indicare esplicitamente gli eseguibili:

```sh
make CLANG=clang LLD=ld.lld READELF=readelf
```

## Ambito della verifica

Questo primo target verifica soltanto la compilazione freestanding e la
produzione di un ELF64 x86-64 senza interprete dinamico. Non è ancora un'immagine
avviabile: non contiene richieste Limine, configurazione bootloader o output
seriale. Il boot in QEMU verrà aggiunto dopo aver fissato il contratto Limine.

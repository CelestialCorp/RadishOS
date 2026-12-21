# Build del kernel canary

## Prerequisiti
- LLVM/Clang e LLD. La versione candidata per la CI è in `toolchain/versions.mk`; non è il pin ufficiale finché non viene approvata dal fondatore.
- GNU Make.
- GNU readelf (GNU binutils).

## Verifica della toolchain candidata
```sh
CLANG=clang-23 LLD=ld.lld-23 READELF=readelf tools/check-toolchain.sh
```
Il controllo rifiuta versioni Clang/LLD diverse dalla candidata.

## Compilazione
```sh
make clean
make CLANG=clang-23 LLD=ld.lld-23 READELF=readelf
make CLANG=clang-23 LLD=ld.lld-23 READELF=readelf verify
```
L'artefatto è `build/kernel.elf`; `build/` non va versionata.

## T1 — Verifica canary
```sh
CLANG=clang-23 LLD=ld.lld-23 READELF=readelf make verify
```
Controlla ELF64, x86-64, assenza di interprete dinamico, sezione `.text`,
simbolo globale `_start`, corrispondenza entry point e assenza di segmenti LOAD RWX.

## Controllo negativo T1

Per verificare che un entry point errato venga rifiutato:

```sh
CLANG=clang-23 LLD=ld.lld-23 READELF=readelf make verify-negative
```

Lo script modifica soltanto una copia temporanea del linker script e richiede
che `make verify` rifiuti l'ELF con entry point `kernel_main`.

## T2 — Riproducibilità
```sh
CLANG=clang-23 LLD=ld.lld-23 READELF=readelf SOURCE_DATE_EPOCH=0 tools/test-reproducible-build.sh
```
Costruisce in due directory pulite, confronta SHA-256 e byte con `cmp`.
Gli artefatti restano in `build/t2-a` e `build/t2-b`.

## CI
`.github/workflows/build.yml` esegue T1/T2 su push, PR verso `main` e
avvio manuale. Archivia log, versioni pacchetto ed ELF per 30 giorni.
È inizialmente informativa: non modifica la ruleset e non rende obbligatorio
alcuno status check. Il runner Ubuntu e i pacchetti host non sono ancora
fissati tramite snapshot immutabile.

## Ambito
Il canary verifica la pipeline compiler/linker. Non è un'immagine Limine,
non dimostra un boot reale e non esegue T3, T4 o T5.

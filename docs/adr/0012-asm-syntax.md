# ADR 0012 — Sintassi Assembly x86-64

- **Stato:** Accepted.
- **Data:** 2026-12-22.
- **Milestone:** M1.
- **Decisione:** usare GNU assembler syntax (GAS), preprocessata da Clang tramite file `.S`.

## Contesto

Il bootstrap x86-64 richiede un entry point Assembly minimo, compilato con la
stessa toolchain LLVM/Clang + LLD del kernel. Occorre evitare una seconda
toolchain NASM e mantenere gli header C condivisibili tramite preprocessing.

## Decisione

Adottare la sintassi GAS in modalità AT&T per l'Assembly x86-64 del kernel.
I sorgenti preprocessati usano estensione `.S` maiuscola e sono compilati da
Clang, che invoca il proprio assembler integrato. NASM non è una dipendenza
della build M1.

## Conseguenze

- I file Assembly del kernel usano sintassi GAS/AT&T coerente.
- I file preprocessati hanno estensione `.S`.
- La compilazione usa Clang e la toolchain fissata in ADR 0013.
- Nuovi sorgenti NASM richiedono una modifica esplicita a questa ADR.
- Le istruzioni e le convenzioni ABI devono essere verificate in CI insieme
  al kernel ELF.

## Evidenza

Il bootstrap M1 è implementato in `kernel/boot/entry.S` e compilato con
Clang tramite le regole in `make/kernel.mk`. Il sorgente usa direttive GAS,
registri AT&T e preprocessing C.

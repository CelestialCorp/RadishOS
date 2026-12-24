# Politica di compatibilità M5

**Stato:** politica iniziale ABI v1 approvata da ADR 0011; non equivale a compatibilità POSIX generale.

## Contratto supportato

- M5 espone una ABI nativa x86-64 v1 per ELF64 statici e freestanding.
- Le strutture pubbliche usano tipi a larghezza fissa, dimensioni verificate e campi riservati zero.
- La libc minima fornisce wrapper per stringhe, memoria, I/O basilare, allocazione e syscall.
- Le applicazioni devono negoziare la versione ABI prima di dipendere da estensioni/versioni future.

## Compatibilità binaria

- Non è ancora promessa compatibilità binaria tra release diverse.
- Una modifica incompatibile a registri, strutture, numeri syscall o semantica richiede una nuova ABI versionata.
- I numeri syscall già assegnati non devono essere riutilizzati con semantica diversa nella stessa versione ABI.
- Le nuove syscall devono avere numeri non assegnati e comportamento documentato per versioni che non le implementano.
- Campi riservati non sono estensioni implicite: devono restare zero finché una versione non li definisce.

## Fuori scope

- POSIX completo, Linux syscall ABI, ELF dinamico/interprete, linking dinamico e compatibilità con applicazioni di altri sistemi.
- Shell, coreutils, package manager e librerie applicative estese.
- Stabilità ABI per driver generali, VFS o servizi M6+.

## Riferimenti

`docs/spec/abi.md`, `docs/spec/abi-versioning.md`, `docs/spec/syscall-model.md`, `include/abi/` e ADR 0011.
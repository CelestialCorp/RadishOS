# ADR 0011 — Versionamento ABI

- **Stato:** Accepted (ABI nativa v1 M5).
- **Milestone:** M5.
- **Autorità:** approvato dal fondatore il 2026-12-23.

## Contesto
Processi ELF64 x86-64 richiedono un contratto per syscall, IPC, strutture condivise e libc. Le strutture kernel-private non devono trapelare nell'ABI.

## Decisione
M5 definisce una ABI nativa v1:
- Tipi interi a larghezza fissa e layout espliciti; nessun puntatore kernel o tipo a larghezza dipendente dalla piattaforma.
- Numero syscall in RAX; argomenti in RDI, RSI, RDX, R10, R8 e R9; risultato/errore in RAX.
- Entry con SYSCALL/SYSRETQ; RCX e R11 sono clobbered. Il kernel valida RIP, RSP e RFLAGS prima del ritorno; contesti non sicuri usano un percorso IRET controllato o terminano il processo.
- La syscall entry seleziona uno stack kernel per-thread attraverso dati per-CPU; non usa lo stack user dopo il cambio di privilegio.
- Versionamento esplicito delle strutture e negoziazione ABI; versioni non supportate falliscono con errore definito.
- Numeri syscall e codici errore centralizzati in header ABI condivisi.
- Separazione rigorosa tra include/abi e header interni del kernel.

## Compatibilità
ABI v1 è il primo contratto nativo, non una promessa POSIX generale. Modifiche incompatibili richiedono nuova versione o negoziazione esplicita. Campi riservati sono inizializzati a zero.

## Conseguenze
Testare layout/offset, negoziazione versione, syscall sconosciute, argomenti non validi, clobber registri e ritorno sicuro. Nessuna syscall dereferenzia puntatori user senza uaccess. La libc è un wrapper sottile.

# ABI nativa RadishOS v1

**Stato:** contratto approvato per M5; implementazione M5 completata e verificata (tipi a larghezza fissa, errori, numeri syscall0–14 con DEVICE_QUERY, negoziazione versione, strutture staticamente verificate; test positivi/negativi in QEMU e host).

## Architettura e tipi
- Target: ELF64, x86-64 long mode, ABI nativa v1.
- Tipi ABI: interi unsigned/signed a 8, 16, 32 e 64 bit; indirizzi user rappresentati come u64 e mai come puntatori kernel.
- Strutture ABI hanno dimensione e allineamento espliciti, campi riservati zero e version field dove l'evoluzione è prevista.
- Non esportare strutture private del kernel, puntatori a oggetti kernel o layout interni scheduler/VM/PCI.

## Syscall
- RAX contiene il numero syscall e al ritorno il risultato o codice errore.
- Argomenti: RDI, RSI, RDX, R10, R8, R9.
- SYSCALL clobbera RCX e R11. La libc dichiara i clobber coerentemente.
- Tutti i puntatori user sono verificati e copiati tramite uaccess; nessuna syscall dereferenzia direttamente un puntatore user.
- Il kernel usa uno stack kernel per-thread dopo l'entry. Il ritorno valida RIP, RSP e RFLAGS e non consente ritorni a indirizzi supervisor o non canonici.

## Errori e versionamento
I codici errore sono stabili e distinti per argomento, handle, permesso, versione, memoria, peer chiuso e risorsa temporaneamente non disponibile. La negoziazione ABI espone versione supportata e rifiuta versioni incompatibili.

## Compatibilità
ABI v1 non implica POSIX generale. Le modifiche incompatibili richiedono una nuova versione ABI o una negoziazione esplicita. Le API libc restano wrapper separati dall'ABI kernel.

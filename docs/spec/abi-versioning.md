# Versionamento ABI nativa

**Stato:** ABI nativa v1 approvata da ADR 0011 e implementata per M5.

## Versione

- `RADISH_ABI_VERSION = 1`; versione minima supportata = 1.
- La syscall `RADISH_SYSCALL_ABI_VERSION` riceve un puntatore a `radish_abi_info_t` e una versione richiesta.
- Se la versione richiesta è inferiore alla minima supportata, restituisce `RADISH_ERR_VERSION`.
- Se il chiamante richiede una versione superiore, il kernel negozia la versione massima implementata che non supera quella richiesta.
- La struttura restituita contiene versione negoziata, flags riservati zero e numero syscall implementate.

## Regole layout

- Tipi ABI a larghezza fissa (`radish_u8/u16/u32/u64` e signed equivalenti).
- Dimensioni e allineamenti delle strutture pubbliche sono verificati con static assertions.
- I campi riservati devono essere zero; valori sconosciuti o flag non supportati sono rifiutati.
- Nessun puntatore kernel, layout scheduler o struttura privata entra nell'ABI.

## Evoluzione

- Aggiunte compatibili possono usare numeri syscall non assegnati o campi riservati soltanto dopo una nuova definizione ABI.
- Cambiamenti incompatibili a registri, layout, semantica o codici errore richiedono una nuova versione ABI.
- Il kernel non interpreta strutture più grandi o versioni sconosciute per supposizione.
- La libc resta un wrapper user-space e non definisce autonomamente il contratto kernel.

## Riferimenti

`include/abi/version.h`, `include/abi/types.h`, `include/abi/syscall.h`, `include/abi/errors.h`, ADR 0011 e `docs/spec/abi.md`.
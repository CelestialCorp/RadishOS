# ADR 0005 — IPC-first

- **Stato:** Accepted (protocollo base M5).
- **Milestone:** M5.
- **Autorità:** approvato dal fondatore il 2026-12-23.

## Contesto
Processi e servizi isolati devono comunicare senza condividere puntatori o strutture kernel.

## Decisione
M5 implementa IPC basato su endpoint e messaggi sincroni con code bounded:
- Un endpoint è un oggetto kernel raggiungibile solo tramite capability.
- I messaggi hanno header ABI versionato e payload inline con limite definito dall'ABI.
- Send/receive possono bloccare usando wait queue M4; il predicato viene ricontrollato secondo la sincronizzazione prevista.
- La coda ha capacità finita; esaurimento produce backpressure/blocco secondo la modalità richiesta, mai crescita illimitata.
- Chiusura, peer terminato ed endpoint non valido restituiscono errori ABI distinti.
- La ricezione copia in user memory tramite uaccess fault-safe e non espone puntatori kernel.
- Capability/handle sono trasferiti solo tramite sezione esplicita con diritti ridotti e verificati.
- Timeout, cancellazione e notifiche generiche non fanno parte del primo contratto, salvo quanto necessario per teardown e terminazione.

## Alternative considerate
IPC asincrono generalizzato e shared memory generalizzata sono rinviati. Endpoint sincroni bounded sono scelti per un contratto iniziale piccolo e testabile.

## Conseguenze
Nessuna coda alloca memoria senza limite. Le operazioni bloccanti non sono invocabili in interrupt context. Ogni wakeup rimuove il thread da una sola wait queue; il chiamante ricontrolla il predicato. Testare backpressure, endpoint chiusi, peer terminato, messaggi malformati e teardown.

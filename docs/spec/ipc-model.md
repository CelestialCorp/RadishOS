# Modello IPC M5

**Stato:** contratto approvato; implementazione M5c completata e verificata (code bounded/FIFO, backpressure, endpoint chiusi, round-trip IPC Ring 3 cross-process, trasferimento capability e uaccess). Evidenze: `tests/kernel/test_ipc.c`, `userland/tests/ipc_sender.c`, `userland/tests/ipc_receiver.c`, `tools/qemu-boot-test.sh`.

## Primitiva
IPC M5 usa endpoint kernel tipizzati e raggiunti tramite capability. Il modello iniziale è sincrono, con code limitate e messaggi inline. La dimensione massima del payload e la capacità della coda sono costanti ABI documentate e testate, non valori scelti dai chiamanti.

## Messaggi
Ogni messaggio include versione, tipo, lunghezza e identificatore di richiesta. Il parser verifica lunghezza minima/massima, versione, campi riservati e limiti prima di copiare il payload. Nessun puntatore kernel viene esposto.

## Blocco e backpressure
Send/receive possono bloccare solo in thread context. Le wait queue M4 sono usate con lock e controllo del predicato per evitare lost wakeups e doppio inserimento. Le code non crescono senza limite. Il chiamante può richiedere comportamento non bloccante; se non c'è spazio/dato riceve un errore ABI di risorsa temporaneamente non disponibile.

## Chiusura e peer failure
La chiusura dell'endpoint, la terminazione del peer e un handle invalido sono condizioni distinte. Il teardown rimuove i thread dalle wait queue in modo coerente e rilascia riferimenti senza use-after-free.

## Capability transfer
Il trasferimento è esplicito e atomico rispetto all'invio del messaggio. Il kernel verifica proprietà, tipo e diritti delegabili e applica solo una riduzione dei diritti. Il messaggio non può contenere puntatori a handle arbitrari di un altro processo. Se la capability viene revocata mentre il messaggio è in coda, la ricezione rifiuta il trasferimento e rilascia il riferimento; un handle revocato non viene mai pubblicato nella tabella del destinatario.

## Fuori scope
Shared memory generalizzata, notifiche asincrone generalizzate, timeout e cancellazione arbitrari sono M5+ salvo requisiti minimi di terminazione.

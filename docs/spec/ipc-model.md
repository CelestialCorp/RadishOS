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
Il trasferimento è esplicito e atomico rispetto all'invio del messaggio. Il kernel verifica proprietà, tipo e diritti delegabili e applica solo una riduzione dei diritti. Il messaggio non può contenere puntatori a handle arbitrari di un altro processo. Se la capability viene revocata mentre il messaggio è in coda, la ricezione rifiuta il trasferimento e conserva il messaggio; un handle revocato non viene mai pubblicato nella tabella del destinatario. La coda conserva il messaggio fino a chiusura dell'endpoint o ad altra gestione esplicita, così un errore non lo consuma.

## Identità e commit della ricezione

`IPC_RECV` può ricevere in R8 un puntatore opzionale a `radish_u64`. Il valore scritto è `sender_pid` acquisito dal messaggio in coda; R8 nullo non richiede la scrittura. La libc espone `radish_ipc_recv` a quattro argomenti e `radish_ipc_recv_from` per richiedere l'identità. Le chiamate sorgente preesistenti a cinque argomenti restano instradate al wrapper di compatibilità.

La ricezione valida prima buffer e puntatore PID, riserva la testa FIFO e una slot handle dedicato (non risolvibile con lookup/close/revoke), tiene un riferimento capability privato, quindi copia messaggio e PID con `copy_to_user`. Il commit pubblica lo slot e rimuove il messaggio dalla coda in una sezione critica con interrupt disabilitati; se il commit dello slot fallisce, la coda viene ripristinata e la prenotazione annullata. In caso di errore prima del commit la prenotazione handle e la riserva di coda vengono annullate, lasciando il messaggio in coda; l'handle non pubblico non è utilizzabile. La riserva serializza i receiver senza mantenere gli interrupt disabilitati durante le copie.

Nella handle table uno slot in prenotazione ha `cap == NULL` e `reserved == true`: `handle_table_lookup`/`lookup_raw` lo rifiutano, `handle_table_insert` lo salta e `handle_table_close`/`revoke` non lo risolvono. `handle_table_commit_reservation` pubblica lo slot trasferendo il riferimento del chiamante; `handle_table_abort_reservation` invalida il valore dell'handle e incrementa la generazione, impedendo il riuso dello slot con lo stesso valore. La pubblicazione e la rimozione dalla coda sono coordinate: non esiste uno stato visibile in cui il messaggio sia stato rimosso ma l'handle non pubblico (o viceversa) sopravviva alla syscall.

La transazione protegge ownership/queue state, non rende atomiche tra loro scritture in indirizzi user distinti: se una copia ha già avuto successo e una successiva fallisce, il buffer scritto può contenere dati mentre la syscall restituisce errore; il messaggio rimane comunque ritentabile. Tra la copia del messaggio e quella del PID la sezione critica esterna è rilasciata (nessun lock tenuto durante l'intera fase di copia); ogni singola `copy_to_user` maschera temporaneamente gli interrupt al suo interno, secondo il disegno uaccess M5 (validazione pagine + copia sulla singola CPU di bootstrap).

## Fuori scope
Shared memory generalizzata, notifiche asincrone generalizzate, timeout e cancellazione arbitrari sono M5+ salvo requisiti minimi di terminazione.

## Evidenze test IPC

- **Kernel unit in QEMU:** FIFO bounded, riserva/commit/abort e conservazione della testa al rollback (`tests/kernel/test_ipc.c`).
- **QEMU/integration Ring 3:** due sender distinti sullo stesso endpoint; PID mittente corretto e diverso dal receiver; puntatore nullo, PID/output non validi, buffer troppo piccolo, errore iniettato alla seconda `copy_to_user` e messaggio ancora presente dopo gli errori.
- **QEMU/integration capability:** PID del sender verificato insieme all'handle trasferito e ai diritti ridotti; un errore iniettato dopo la copia del messaggio verifica anche il rollback dell'handle provvisorio (`tests/kernel/test_capability.c`, `userland/tests/cap_receiver.c`).
- **Host/unit:** non è presente un harness host per syscall IPC; il comportamento privilegiato viene verificato nel kernel QEMU, non simulato come test host.

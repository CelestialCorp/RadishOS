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

La ricezione valida prima buffer e puntatore PID, riserva logicamente la testa FIFO, prepara un eventuale handle trasferito con un riferimento capability distinto, quindi copia il messaggio e il PID con `copy_to_user`. La rimozione dalla coda è il commit e avviene solo dopo entrambe le copie riuscite. In caso di errore l'handle provvisorio viene chiuso e la riserva annullata, lasciando il messaggio in coda. La riserva serializza i receiver senza mantenere gli interrupt disabilitati durante le copie.

La transazione protegge ownership/queue state, non rende atomiche tra loro scritture in indirizzi user distinti: se una copia ha già avuto successo e una successiva fallisce, il buffer scritto può contenere dati mentre la syscall restituisce errore; il messaggio rimane comunque ritentabile.

## Fuori scope
Shared memory generalizzata, notifiche asincrone generalizzate, timeout e cancellazione arbitrari sono M5+ salvo requisiti minimi di terminazione.

## Evidenze test IPC

- **Kernel unit in QEMU:** FIFO bounded, riserva/commit/abort e conservazione della testa al rollback (`tests/kernel/test_ipc.c`).
- **QEMU/integration Ring 3:** due sender distinti sullo stesso endpoint; PID mittente corretto e diverso dal receiver; puntatore nullo, PID/output non validi, buffer troppo piccolo, errore iniettato alla seconda `copy_to_user` e messaggio ancora presente dopo gli errori.
- **QEMU/integration capability:** PID del sender verificato insieme all'handle trasferito e ai diritti ridotti; un errore iniettato dopo la copia del messaggio verifica anche il rollback dell'handle provvisorio (`tests/kernel/test_capability.c`, `userland/tests/cap_receiver.c`).
- **Host/unit:** non è presente un harness host per syscall IPC; il comportamento privilegiato viene verificato nel kernel QEMU, non simulato come test host.

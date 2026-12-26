# ADR 0020 — Identità autenticata del mittente e canale di risposta IPC

- **Stato:** Proposed
- **Milestone:** M6 remediation
- **Data:** 2026-12-25
- **Autorità:** proposta architetturale da sottoporre ad approvazione indipendente prima dell'implementazione.
- **Stato di implementazione (2026-12-25):** il kernel implementa già
  l'identità del mittente e la ricezione transazionale (`aeb61c6`,
  `2ae7318`) e i server VFS/DevMgr usano la reply capability di §2. Lo
  stato resta **Proposed** finché non arriva l'approvazione formale:
  l'implementazione presente non è una approvazione retroattiva.

## Contesto

L'IPC M5 consegna al ricevente un header e un payload. Il campo `cap_handle` dell'header è scritto dal kernel quando viene trasferita una capability: non è un puntatore e non identifica automaticamente il processo mittente.

Il kernel conosce il processo che esegue `RADISH_SYSCALL_IPC_SEND`, ma `endpoint_message_t` non conserva attualmente questa identità. Il syscall `IPC_RECV` ha già il quinto argomento ABI (R8) inutilizzato.

Il server deve poter distinguere in modo autenticato i processi client. Inoltre, deve disporre di un'autorizzazione effettiva per rispondere: conoscere il PID o ricevere il numero di un handle appartenente alla tabella del client non concede tale autorizzazione.

## Decisione proposta

Separare esplicitamente **identità del mittente** e **autorizzazione alla risposta**.

### 1. Identità del mittente

- Il kernel registra in ogni messaggio l'identità del processo che ha eseguito `IPC_SEND`.
- L'identità esposta all'ABI è un `radish_u64 sender_pid`, scritto opzionalmente dal kernel tramite il quinto argomento di `IPC_RECV` (R8).
- R8 è un puntatore user-space a `radish_u64`, non a `radish_handle_t`.
- Se il puntatore è NULL, il kernel non scrive l'identità. Se non è NULL, l'intero intervallo di output viene validato prima che il messaggio venga rimosso dalla coda.
- L'identità è derivata dal processo corrente nel kernel; il client non può dichiarare o falsificare il PID nel payload.
- Il PID non viene riutilizzato durante la vita del kernel. L'allocatore degli ID deve arrestare nuove assegnazioni prima di un wrap-around, anziché tornare a un valore già usato.

La libc mantiene `radish_ipc_recv(handle, buffer, length, flags)` e aggiunge `radish_ipc_recv_from(handle, buffer, length, flags, sender_pid_out)`. Il wrapper esistente passa NULL in R8 e conserva il comportamento precedente.

### 2. Autorizzazione alla risposta

Non viene restituito al server il numero di un handle appartenente alla handle table del client. Gli handle restano locali al processo che li possiede.

Il client che desidera una risposta:

1. crea un endpoint dedicato alla risposta;
2. conserva la capability locale con diritto `RECV`;
3. invia la richiesta trasferendo al server una capability derivata con il solo diritto `SEND`, usando il meccanismo di trasferimento già presente in `IPC_SEND`;
4. imposta `cap_rights = RADISH_RIGHT_SEND` e passa la capability sorgente nell'argomento già previsto dal syscall.

Il kernel verifica `DELEGATE`, deriva la capability con diritti ridotti e la installa nella handle table del server al momento della ricezione. Il kernel scrive il nuovo handle locale del server in `header.cap_handle`.

Il server risponde usando quell'handle come endpoint di destinazione di `radish_ipc_send`. Non lo interpreta mai come indirizzo di memoria. La risposta contiene header e payload contigui in un singolo messaggio.

Per il protocollo request/response M6, il client crea un endpoint dedicato per richiesta; il server invia una sola risposta applicativa e chiude l'handle ricevuto dopo l'invio. Il client riceve la risposta, quindi revoca la capability sorgente per invalidare eventuali capability derivate ancora esistenti, e chiude il proprio handle.

La garanzia one-response è una regola del protocollo applicativo, non una proprietà one-shot del tipo capability. Una futura primitiva one-shot potrà essere introdotta solo con una ADR separata, se necessaria.

### 3. Semantica del messaggio

- `header.cap_handle == 0` significa che non è stata trasferita alcuna capability.
- Un valore non nullo in `header.cap_handle` è sempre un handle installato nella handle table del ricevente.
- Il PID del mittente è metadato kernel separato dal campo capability.
- `request_id` resta caller-defined e viene copiato nella risposta dal server.
- Il payload resta limitato a `RADISH_IPC_PAYLOAD_MAX`; header e payload vengono inviati in un'unica operazione.

### 4. Compatibilità ABI

- Nessun nuovo numero di syscall.
- `RADISH_SYSCALL_COUNT` non cambia per questa estensione.
- `RADISH_ABI_VERSION` resta invariata: R8 era già un argomento riservato e i client esistenti passano zero.
- La struttura `radish_ipc_header_t` resta di 24 byte.
- `cap_handle` conserva esclusivamente la semantica di capability transfer.

## Conseguenze per VFS e Device Manager

- VFS usa `sender_pid` autenticato come chiave di ownership delle risorse per-processo, insieme all'ID FD locale al processo.
- DevMgr e VFS usano la capability di risposta trasferita in `header.cap_handle` per il routing; non usano PID o handle del client come destinatario IPC.
- Ogni handler verifica che la richiesta contenga la capability di risposta richiesta dal protocollo e che il diritto effettivo sia sufficiente.
- I messaggi di risposta sono costruiti in un buffer contiguo e inviati con una sola chiamata IPC.
- Le risposte devono controllare gli errori di invio, compresi endpoint chiuso e coda piena.

Questa ADR non definisce da sola il cleanup immediato delle risorse VFS quando un processo client termina senza inviare `close`. Tale problema richiede un contratto di notifica di terminazione o una strategia di reclamation separata; non si deve dichiarare che la chiusura degli handle kernel pulisca automaticamente gli FD server-side.

## Test richiesti

1. Un messaggio ricevuto espone il PID effettivo del processo mittente, non un valore dichiarato nel payload.
2. Un puntatore `sender_pid_out` non valido causa errore senza consumare il messaggio.
3. Un client senza capability `DELEGATE` non può trasferire una capability di risposta.
4. La capability ricevuta dal server è locale alla sua handle table e possiede solo `SEND`.
5. Il server può rispondere all'endpoint dedicato e il client riceve la risposta completa in un singolo messaggio.
6. La revoca della capability sorgente impedisce ulteriori invii attraverso la capability derivata.
7. I client M5 che passano NULL in R8 conservano il comportamento precedente.
8. Test negativi per handle trasferito non valido, diritti eccessivi, endpoint chiuso, coda piena e payload oltre il limite.

## Questioni non risolte da questa ADR

- Notifica affidabile di terminazione dei processi ai server user-space.
- Semantica completa di directory capability, revoca e ownership FD nel VFS.
- Contratto e atomicità di `PROCESS_SPAWN`.
- Eventuale primitive kernel one-shot per le reply capability.

Questi aspetti richiedono decisioni separate prima delle rispettive implementazioni.

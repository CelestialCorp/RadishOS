# Modello capability M5

**Stato:** contratto approvato; implementazione M5c–M5d completata e verificata, estesa in M6 al tipo PROCESS_MANAGER. Handle table con generazioni, diritti tipizzati per oggetto, derivazione strettamente riduttiva, trasferimento IPC e revoca ricorsiva anche tra processi. Evidenze: `tests/kernel/test_usermode.c`, `tests/kernel/test_capability.c`, `userland/tests/cap_owner.c`, `userland/tests/cap_receiver.c`.

## Oggetti e handle
Le capability sono riferimenti kernel tipizzati con diritti. Un processo vede solo handle locali alla propria tabella. Gli handle non sono indirizzi, indici globali prevedibili o puntatori kernel. Il kernel valida handle, generazione, tipo, stato e diritti ad ogni uso.

## Diritti
I diritti sono bitmask definiti per tipo di oggetto. Un'operazione richiede il diritto minimo necessario. Diritti sconosciuti o riservati sono rifiutati. Non esiste un diritto generico che permetta di ignorare i controlli.

## Diritti per tipo

| Tipo oggetto | Diritti ammessi | Operazioni |
| --- | --- | --- |
| Endpoint | SEND, RECV, DELEGATE | Invio, ricezione e delega di una capability con diritti strettamente ridotti. |
| Device | QUERY, DELEGATE | Lettura dei soli metadati device e delega ridotta. |
| Process manager | SPAWN, DELEGATE | Authority kernel-owned per la futura creazione di processi e delega ridotta. |

Il kernel rifiuta diritti non previsti per il tipo di oggetto; una capability Device non può essere usata come endpoint IPC.

`RADISH_OBJECT_PROCESS_MANAGER` vale `3`. `RADISH_RIGHT_SPAWN` vale `0x1`, lo stesso valore numerico di `RADISH_RIGHT_SEND`. Il significato è tipizzato: il bit è SPAWN su PROCESS_MANAGER ed è SEND su ENDPOINT. Non è un secondo diritto SEND né un diritto globale. `RADISH_RIGHT_DELEGATE` resta `0x8` e `RADISH_RIGHT_MASK` resta `0x0f`.

PROCESS_MANAGER non è ottenibile tramite una syscall user-space generica. Nessuna concessione bootstrap a init o al Supervisor è prevista da questo blocco. La syscall PROCESS_SPAWN resta non implementata.

## Derivazione
La capability derivata deve riferirsi allo stesso oggetto o a un oggetto figlio consentito dal tipo, e i diritti risultanti devono essere un sottoinsieme stretto dei diritti sorgente. Nessuna derivazione può creare autorità nuova o elevare privilegi.

## Revoca e lifetime
Ogni derivazione registra il legame con la sorgente. La revoca invalida l'intero sottoalbero derivato. Le entry revocate non sono riutilizzabili come handle validi; la generazione impedisce stale-handle reuse. Il reference counting dell'oggetto è indipendente dai diritti. Il contatore di generazione è a 24 bit: quando raggiunge il massimo, lo slot viene ritirato definitivamente invece di fare wrap e poter aliasare un handle obsoleto.

## IPC e device
Il trasferimento di capability è esplicito, con diritti ulteriormente ridotti e convalidati dal kernel. Le capability di dispositivo non forniscono isolamento DMA hardware. Senza IOMMU attiva non si concedono buffer DMA arbitrari ai processi user-space.

## Test obbligatori
Handle invalido/stale, tipo errato, diritto mancante, escalation, derivazione non consentita, revoca ricorsiva, doppia revoca, teardown e lifetime con riferimenti pendenti.

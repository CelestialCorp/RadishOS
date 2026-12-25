# Service lifecycle — Supervisor (M6)

## Scopo

Il Supervisor è il gestore del ciclo di vita dei servizi di RadishOS.
Esegue in user space (Ring 3) come processo isolato e gestisce la
registrazione, l'avvio, l'arresto, il monitoraggio e il restart dei
servizi di sistema.

## Stati del servizio

Ogni servizio si trova in uno dei seguenti stati:

| Stato | Descrizione |
|-------|-------------|
| NEW | Registrato, non ancora avviato |
| STARTING | Avvio in corso |
| RUNNING | In esecuzione |
| STOPPED | Arrestato |
| FAILED | Errore irreversibile |
| RESTARTING | Riavvio in corso |

## Transizioni di stato

Il ciclo di vita tipico è:

```
NEW -> STARTING -> RUNNING -> STOPPED
   \-> STARTING -> RUNNING -> FAILED -> RESTARTING -> RUNNING
```

Un servizio in stato FAILED può essere riavviato (transizione a
RESTARTING e poi RUNNING) se la restart policy lo consente.

## Registrazione

I servizi vengono registrati dal Supervisor all'avvio con:
- Nome univoco
- Percorso dell'immagine eseguibile (nell'initrd o VFS)
- Politica di restart
- Numero massimo di tentativi di restart
- Dipendenze (ID di altri servizi)

## Dipendenze e ordine di avvio

I servizi vengono avviati solo quando tutte le loro dipendenze sono in
stato RUNNING. Il Supervisor esegue più passaggi di avvio finché non
ci sono più servizi da avviare. I servizi con dipendenze non
soddisfatte vengono marcati come FAILED.

## Politiche di restart

| Policy | Descrizione |
|--------|-------------|
| NO | Nessun restart dopo un fallimento |
| ON_FAILURE | Restart solo se il servizio fallisce (max N tentativi) |
| ALWAYS | Restart sempre (salvo stop esplicito) |

I restart sono limitati per prevenire loop infiniti. Quando il numero
massimo di tentativi è raggiunto, il servizio resta in stato FAILED.

## Cleanup e revoca capability

Quando un servizio viene arrestato o fallisce:
1. Il processo viene terminato
2. Le sue risorse vengono rilasciate
3. Le capability concesse al servizio vengono revocate
4. I file descriptor associati vengono invalidati

Attuazione attuale: nessun servizio viene spawnato dal Supervisor
(contratto spawn mancante), quindi i passi 1–4 non hanno un processo su
cui operare; `supervisor_stop_service` cambia solo lo stato registrato.
Terminazione, revoca e cleanup reali richiedono il contratto di spawn.

In caso di crash del driver, le risorse DMA ancora potenzialmente in
uso non vengono rilasciate finché il dispositivo non è messo in stato
di quiesce. Il dispositivo viene marcato offline.

## Bootstrap

Il Supervisor è avviato dal kernel tramite il percorso di boot M5:
1. Il kernel carica init da initrd (percorso M5 esistente)
2. init avvia il Supervisor dall'initrd
3. Il Supervisor registra e avvia i servizi noti (devmgr, VFS, shell)

Non esistono due percorsi di avvio concorrenti; l'avvio M5 non viene
rotto.

**Stato di implementazione (2026-12-25) — deviazione nota.** Il percorso
reale in `kernel/kernel.c` è: il kernel avvia init (che termina senza
avviare nulla), poi avvia **direttamente dal kernel** devmgr e supervisor
dall'initrd (`initrd_boot_devmgr_init`/`initrd_boot_supervisor_init`);
VFS e shell non sono avviati da alcun percorso. Inoltre il Supervisor
non può avviare processi (contratto `PROCESS_SPAWN` non definito): un
tentativo di start lascia il servizio in `FAILED`, mai in `RUNNING`.
La sequenza di questa sezione resta il modello di riferimento; la
riconciliazione richiede una decisione architetturale (vedi
`docs/roadmap/m6-remediation-report.md` §F).

## Distinzione tra tipi di errore

| Errore | Descrizione |
|--------|-------------|
| Panic del kernel | Errore irreversibile del kernel, arresto del sistema |
| Errore di boot | Impossibilità di completare l'avvio iniziale |
| Crash di un servizio | Un servizio user-space termina inaspettatamente |
| Fallimento di un driver | Un driver non riesce a inizializzare o gestire un dispositivo |
| Errore di dipendenza | Un servizio non può avviarsi perché una dipendenza manca |
| Impossibilità di riavvio | Politica di restart non consente ulteriori tentativi |

Il recovery non è un semplice halt: il sistema tenta il restart dei
servizi secondo le politiche definite prima di considerare l'avvio
fallito.

## Limitazioni

- Nessun restart infinito (limite di tentativi configurabile)
- Nessun supporto per hotplug di servizi
- Nessun shared memory o IPC asincrono generalizzato (M5/M6)
- Nessun isolamento DMA hardware (nessuna IOMMU)

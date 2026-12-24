# Modello syscall M5

**Stato:** entry SYSCALL/SYSRETQ, dispatcher e syscall ABI v1 implementati; puntatori user validati tramite uaccess.

## Convenzione x86-64

| Registro | Uso |
| --- | --- |
| RAX | Numero syscall in ingresso; risultato o codice errore in uscita. |
| RDI, RSI, RDX, R10, R8, R9 | Argomenti 1–6. |
| RCX, R11 | Clobbered da SYSCALL/SYSRETQ (RIP e RFLAGS di ritorno). |

Entry salva il contesto, seleziona lo stack kernel per-thread tramite i dati CPU e dispatcha soltanto frame provenienti da Ring 3. Il ritorno valida RIP, RSP e RFLAGS; indirizzi supervisor/non canonici e flag privilegiati non sono accettati.

## Numeri syscall ABI v1

| Numero | Nome | Funzione |
| ---: | --- | --- |
| 0 | ABI_VERSION | Negoziazione versione ABI. |
| 1 | LOG | Log limitato da user space. |
| 2 | PROCESS_EXIT | Termina il processo corrente. |
| 3 | PROCESS_ID | Restituisce PID corrente. |
| 4 | YIELD | Cede la CPU allo scheduler. |
| 5 | MEM_MAP | Mappa memoria anonima user. |
| 6 | MEM_UNMAP | Rimuove mapping user. |
| 7 | IPC_ENDPOINT_CREATE | Crea endpoint e capability locale. |
| 8 | IPC_SEND | Invia messaggio bounded e capability opzionale. |
| 9 | IPC_RECV | Riceve messaggio e capability opzionale. |
| 10 | HANDLE_CLOSE | Chiude un handle locale. |
| 11 | CAP_DERIVE | Deriva capability con diritti strettamente ridotti. |
| 12 | CAP_REVOKE | Revoca capability e discendenti. |
| 13 | CAP_QUERY | Legge tipo, diritti e stato capability. |
| 14 | DEVICE_QUERY | Legge metadati device con diritto QUERY. |

## Regole di validazione

- Ogni syscall sconosciuta restituisce `RADISH_ERR_UNSUPPORTED`.
- Tutti i puntatori user passano tramite `copy_from_user`, `copy_to_user` o i controlli `uaccess` equivalenti.
- Le strutture con campi reserved richiedono zero; dimensioni e flag sono bounded.
- Gli handle vengono verificati per slot, generazione, stato, tipo e diritti.
- Le operazioni bloccanti avvengono solo in thread context; le wait queue ricontrollano il predicato dopo il wakeup.
- Gli errori ABI distinguono handle invalido, permesso, tipo, versione, memoria, peer chiuso e risorsa temporaneamente non disponibile.

## Riferimenti

`include/abi/syscall.h`, `kernel/arch/x86_64/cpu/syscall_entry.S`, `kernel/arch/x86_64/cpu/syscall.c`, `kernel/sys/syscall.c`, `kernel/mm/uaccess.c` e ADR 0011.
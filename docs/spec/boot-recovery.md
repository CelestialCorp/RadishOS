# Boot failure e recovery (M6)

## Scopo

Questo documento descrive come RadishOS gestisce i fallimenti di boot,
il recovery e il ciclo di vita dei servizi durante l'avvio.

## Percorso di bootstrap

Il percorso di boot di RadishOS è unico e coerente:

1. **Limine** carica il kernel e il modulo initrd
2. Il kernel inizializza i sottosistemi M1–M5 (CPU, memoria, processi,
   IPC, capability, syscall, VirtIO Block)
3. Il kernel avvia il primo processo `init` da initrd (M5)
4. Il kernel avvia il **devmgr** da initrd (M6)
5. Il kernel avvia il **VFS** da initrd (M6)
6. Il kernel avvia il **Supervisor** da initrd (M6)
7. Il Supervisor registra i servizi noti; l'avvio effettivo resta
   impedito finché il contratto `PROCESS_SPAWN` non è approvato

La shell è inclusa nell'initrd ma non viene avviata da un percorso
funzionante: il contratto ABI per input interattivo e spawn non esiste.

Non esistono due percorsi di avvio concorrenti. L'avvio M5 non viene
rotto dall'introduzione del Supervisor M6.

## Tipi di fallimento

RadishOS distingue chiaramente tra diversi tipi di fallimento:

| Tipo | Descrizione | Gestione |
|------|-------------|----------|
| Panic del kernel | Errore irreversibile del kernel | Arresto del sistema |
| Errore di boot | Impossibilità di completare l'avvio | Halt o retry |
| Crash di un servizio | Servizio user-space terminato | Restart secondo policy |
| Fallimento di un driver | Driver non inizializzabile | Dispositivo marcato offline |
| Errore di dipendenza | Servizio senza dipendenze soddisfatte | Marcato FAILED |
| Impossibilità di riavvio | Limite di tentativi raggiunto | Servizio resta FAILED |

Non chiamare "recovery" un semplice halt.

## ACPI e tabelle firmware mancanti

Le tabelle ACPI (RSDP, XSDT/RSDT, MADT) sono opzionali. Se mancanti o
non valide:
- Il kernel registra un avviso e continua
- L'I/O APIC non viene inizializzato se nessuna istanza è trovata
- Il routing degli interrupt potrebbe non essere disponibile
- Il sistema rimane funzionante con il solo PIC legacy

## I/O APIC assente

Se nessuna I/O APIC è trovata nelle tabelle ACPI:
- Il kernel continua senza I/O APIC
- Le interrupt vengono gestite tramite il PIC legacy
- Il Device Manager non può assegnare IRQ tramite I/O APIC

## Device Manager non disponibile

Se devmgr non può essere avviato:
- Nessuna enumerazione dei dispositivi oltre a quella già fatta dal kernel
- Nessun driver user-space può essere avviato
- Il sistema rimane funzionante con i driver kernel-space esistenti

## Supervisor non disponibile

Se il Supervisor non può essere avviato:
- Nessuna gestione del ciclo di vita dei servizi
- Nessun restart automatico dei servizi
- I servizi avviati manualmente rimangono in esecuzione senza monitoraggio

## Recovery

Il recovery non è un semplice halt. Il sistema:

1. Tenta di riavviare i servizi falliti secondo le politiche definite
2. Marca i dispositivi con driver crashati come offline
3. Non rilascia risorse DMA ancora potenzialmente in uso
4. Mantiene il sistema in uno stato sicuro finché non è possibile il ripristino

## Limiti documentati

- Nessuna IOMMU: nessun isolamento DMA hardware
- Nessun hotplug di dispositivi o servizi
- Nessun supporto per MSI/MSI-X
- Il bootstrap di init da initrd è l'unico percorso supportato

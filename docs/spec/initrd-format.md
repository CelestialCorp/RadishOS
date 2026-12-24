# Formato initrd RadishOS M5

**Stato:** contratto approvato da ADR 0009; implementazione completata (parser ristretto `kernel/initrd/ustar.c`, wrapper modulo Limine, generatore deterministico `tools/mkinitrd.py`, test host `make test-initrd` e unit kernel M5:PASS) e verificata su archivi reali e corrotti.

## Contenitore
Archivio uSTAR non compresso consegnato come modulo initrd Limine. Il parser riceve base e size già validati e non legge mai oltre l'intervallo.

## Validazione
- Controllare overflow di base+size e di ogni offset/round-up a blocchi da 512 byte.
- Verificare checksum uSTAR, magic e version.
- Analizzare i campi numerici ottali con parser rigoroso e rilevare overflow.
- Verificare che header, payload e padding siano interamente contenuti nel modulo.
- Richiedere i blocchi di terminazione previsti.
- Rifiutare path assoluti, componenti "."/"..", nomi duplicati ambigui e nomi non terminati o non rappresentabili.
- Accettare solo file regolari e directory nel sottoinsieme bootstrap. Rifiutare symlink, hardlink, device node, PAX, GNU extensions e sparse files.
- Esporre contenuti read-only.

## Generazione

`tools/mkinitrd.py` applica le stesse restrizioni di percorso del parser: nome relativo, componenti non vuoti e diversi da `.`/`..`, nessun carattere di controllo, massimo 100 byte uSTAR, nomi univoci e nessun conflitto file/directory. Il generatore rifiuta output che sovrascriverebbero un input e limita l'archivio finale a 64 MiB. `make test-initrd` esegue test host di riproducibilità e casi negativi del generatore.

## Bootstrap
Il processo init è caricato soltanto dal percorso esatto previsto nella configurazione bootstrap, da un file regolare e dopo la validazione completa del suo contenuto ELF. In caso di modulo assente o corrotto il boot fallisce in modo esplicito e diagnostico.

## Test
Archivio valido, vuoto, troncato, checksum errato, dimensione ottale invalida, overflow, path traversal, tipo non supportato, payload fuori range e terminatore mancante.

# ADR 0009 — Formato initrd uSTAR

- **Stato:** Accepted (contratto iniziale M5).
- **Milestone:** M5.
- **Autorità:** approvato dal fondatore il 2026-12-23.

## Contesto

Il primo processo user-space deve essere caricato da un archivio iniziale controllato. Il formato deve essere semplice da generare, ispezionare e validare senza filesystem scrivibile.

## Decisione

M5 usa un archivio POSIX uSTAR (ustar magic/version) non compresso, fornito come modulo initrd da Limine:
- Il modulo è identificato tramite il protocollo Limine e validato prima di leggere qualsiasi byte.
- Il parser opera esclusivamente entro l'intervallo base+size verificato, con controlli overflow per ogni offset e lunghezza.
- Ogni header ha checksum verificato, magic/version riconosciuti, dimensioni ottali parse in modo rigoroso e terminazione archive valida.
- Sono accettati solo file regolari e directory nel sottoinsieme richiesto dal bootstrap; link simbolici, hard link, device node, sparse file, estensioni PAX/GNU e path traversal sono rifiutati.
- I nomi sono normalizzati e non possono contenere componenti "." o "..", path assoluti, separatori iniziali o duplicati ambigui.
- Il parser espone una vista read-only; non copia né modifica l'archivio sorgente.
- Il processo init è caricato soltanto da un file regolare con percorso esatto configurato dal bootstrap.

## Alternative considerate

- Filesystem proprietario: rifiutato per l'onere di tooling e ispezione.
- CPIO newc: valido ma non scelto perché la struttura iniziale del progetto ha già previsto uSTAR.
- uSTAR non compresso: scelto per semplicità, determinismo e parser ristretto.

## Conseguenze

Il generatore deve produrre output deterministico. Testare checksum errato, header troncato, dimensione fuori intervallo, numeri ottali malformati, path traversal, tipi non supportati e archive terminator mancante. L'initrd è read-only e non sostituisce VFS o filesystem persistente.

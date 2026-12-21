# Strategia dei test T1–T5

**Stato:** baseline approvata dal fondatore; dettagli operativi in consolidamento. Questa specifica non dichiara alcun test già eseguito o superato.

## Regole comuni

Ogni test deve registrare:
- identificatore e versione della specifica;
- prerequisiti e versioni degli strumenti;
- comando esatto;
- timeout;
- exit code;
- log integrale;
- hash degli artefatti rilevanti;
- esito binario PASS/FAIL.

Un test non può passare con una valutazione soggettiva o una "differenza motivata" non prevista dal criterio.

## T1 — Canary toolchain

**Scopo:** dimostrare che la toolchain fissata produce un ELF freestanding x86-64.

Il canary deve essere compilato con la tripla target esplicita e senza dipendenze runtime host non previste. Le verifiche minime dell'artefatto sono:
- ELF class ELF64;
- machine x86-64;
- assenza di interprete dinamico;
- simboli/entry point attesi;
- program header e sezioni coerenti con il linker script del test.

**Proposta di gate M0:** T1 deve essere eseguibile e superato con versioni esatte della toolchain registrate. L'attuale target Makefile contiene controlli ELF64, machine e assenza di INTERP, ma la sua esecuzione non è stata verificata in questa sessione.

## T2 — Riproducibilità della build

**Scopo:** verificare che due build pulite, eseguite con la stessa toolchain fissata e lo stesso input, producano artefatti identici secondo il criterio di confronto approvato.

La procedura deve:
1. partire da due directory di lavoro pulite;
2. usare lo stesso commit sorgente e la stessa immagine/toolchain;
3. applicare le stesse opzioni di normalizzazione dei percorsi;
4. registrare comandi, ambiente e versioni;
5. confrontare gli hash degli artefatti.

Le opzioni Clang da valutare e fissare nel profilo riproducibile includono `-ffile-prefix-map`, `-ffile-compilation-dir` e `-Wdate-time` trattato come errore. La loro adozione effettiva deve essere verificata con la toolchain scelta.

**Proposta di gate M0:** T2 deve essere eseguibile e superato; un confronto tra build non pulite o con ambienti non identificati non è prova valida.

## T3 — Boot positivo in QEMU

**Scopo:** dimostrare che l'immagine M1 viene caricata dal bootloader e raggiunge il punto di inizializzazione minima previsto.

Criteri da rendere binari nell'harness M1:
- QEMU termina entro il timeout;
- il log seriale contiene i marcatori di boot attesi, in ordine;
- il kernel segnala il risultato del test;
- l'exit status del processo QEMU è interpretato secondo il protocollo host-side.

Su x86-64, il meccanismo di uscita emulato deve essere scelto e documentato (ad esempio il dispositivo QEMU `isa-debug-exit`); non assumere semihosting disponibile. Il formato del marcatore seriale e il codice di uscita devono essere specificati insieme.

## T4 — Boot negativo controllato

**Scopo:** verificare che una configurazione di boot non ammessa venga rifiutata in modo deterministico, senza proseguire con uno stato CPU/memoria incompatibile.

Un caso negativo candidato è richiedere una modalità di paging fuori dall'intervallo ammesso e verificare il rifiuto del boot da parte del bootloader. La procedura deve fissare:
- configurazione esatta;
- evidenza attesa del rifiuto;
- comportamento di QEMU al termine;
- timeout e criterio PASS/FAIL.

T4 non deve essere dichiarato superato finché il caso negativo non è automatizzato e ripetibile.

## T5 — Gestione controllata di eccezione

**Scopo:** verificare che un'eccezione CPU raggiunga un gestore del kernel e produca una diagnostica/esito controllato, senza loop o reset incontrollati.

**Dipendenza:** la roadmap colloca IDT ed eccezioni in M2. Perciò T5 resta nella baseline complessiva T1–T5, ma il suo gate di esecuzione è M2, non M0 o M1, salvo approvazione esplicita di una modifica alla roadmap.

Il test deve fissare l'eccezione di prova, il marcatore seriale, il comportamento terminale e la configurazione QEMU che impedisce un reboot automatico di nascondere il risultato.

## Allocazione per milestone

| Test | Milestone di definizione | Milestone gate | Stato |
| --- | --- | --- | --- |
| T1 | M0 | M0 | Da eseguire e archiviare |
| T2 | M0 | M0 | Da automatizzare, eseguire e archiviare |
| T3 | M0/M1 | M1 | Richiede boot Limine reale |
| T4 | M0/M1 | M1 | Richiede caso negativo automatizzato |
| T5 | M0/M2 | M2 | Dipende da IDT ed eccezioni |

## Stato delle prove

Nessuna prova di build, riproducibilità o esecuzione QEMU è allegata a questo documento. Il contenuto definisce la specifica di test; l'esito resta NON ESEGUITO fino all'archiviazione di comandi, log, exit code e hash.

# Strategia dei test T1–T5

**Stato:** baseline approvata dal fondatore; dettagli operativi in consolidamento. Questa specifica non dichiara alcun test già eseguito o superato.

## Regole comuni
Ogni test registra identificatore/versione della specifica, prerequisiti,
versioni strumenti, comando esatto, timeout, exit code, log integrale,
hash degli artefatti ed esito binario PASS/FAIL. Nessun criterio soggettivo.

## T1 — Canary toolchain
Dimostrare che la toolchain fissata produce un ELF freestanding x86-64.
Verifiche: ELF64; machine x86-64; no INTERP; simbolo globale funzione
`_start`; entry point uguale all'indirizzo di `_start`; sezione `.text`;
nessun LOAD contemporaneamente W ed E. Non dimostra il futuro layout Limine.

**Proposta di gate M0:** T1 deve passare con versioni esatte registrate.
La versione candidata è in `toolchain/versions.mk`; resta Proposed fino
all'approvazione del fondatore.

## T1 — Controllo negativo dell'entry point

Lo script `tools/test-verify-negative.sh` ricompila temporaneamente il canary
con `kernel_main` come ELF entry point. `make verify` deve fallire perché
l'entry point non coincide con il simbolo globale `_start`. Se la verifica
accetta l'ELF errato, il test negativo fallisce. La prova non modifica il
linker script versionato.

## T2 — Riproducibilità
Due build pulite con stesso commit e strumenti devono produrre artefatti
identici. `tools/test-reproducible-build.sh` usa due directory pulite,
`LC_ALL=C`, `TZ=UTC`, `SOURCE_DATE_EPOCH=0`, registra ambiente e SHA-256
e confronta i file con `cmp`.

**Proposta di gate M0:** T2 deve essere eseguibile e superato.

## T3 — Boot positivo QEMU
Gate M1: boot Limine reale, marcatori seriali ordinati, timeout ed exit status
host-side definiti. Su x86-64 valutare `isa-debug-exit`; non presumere
semihosting.

## T4 — Boot negativo controllato
Gate M1: caso negativo, configurazione, evidenza attesa, timeout e PASS/FAIL
deterministici documentati e automatizzati.

## T5 — Gestione controllata eccezione
Gate M2: dipende da IDT ed eccezioni. Resta nella baseline T1–T5, ma non è
gate M0/M1 salvo modifica esplicita della roadmap.

## Automazione CI
`.github/workflows/build.yml` esegue T1/T2 su PR verso `main`, push sui
branch configurati e avvio manuale. Log, versioni pacchetto ed ELF sono
conservati come artifact per 30 giorni. La CI è informativa finché non viene
approvato uno status check obbligatorio. Non esegue QEMU e non dichiara T3–T5.

## Allocazione
| Test | Definizione | Gate | Stato |
| --- | --- | --- | --- |
| T1 | M0 | M0 proposto | Da eseguire in CI con candidata |
| T2 | M0 | M0 proposto | Script automatizzato; da eseguire in CI |
| T3 | M0/M1 | M1 | Richiede boot Limine |
| T4 | M0/M1 | M1 | Richiede caso negativo automatizzato |
| T5 | M0/M2 | M2 | Dipende da IDT/eccezioni |

## Evidenze precedenti
Il canary ha superato T1 e T2 in precedenti ambienti con Clang/LLD 17.0.0
e 17.0.6. Sono prove storiche, non approvano 23.1.8 e non chiudono i gate.
QEMU non era disponibile negli ambienti precedenti; T3–T5 restano non eseguiti.

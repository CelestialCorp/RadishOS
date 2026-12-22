# Strategia dei test T1–T5

**Stato:** baseline approvata dal fondatore; dettagli operativi in consolidamento. Le sezioni di definizione non implicano esiti; le sezioni di evidenza riportano esclusivamente risultati legati a commit e run specifici.

## Regole comuni
Ogni test registra identificatore/versione della specifica, prerequisiti,
versioni strumenti, comando esatto, timeout, exit code, log integrale,
hash degli artefatti ed esito binario PASS/FAIL. Nessun criterio soggettivo.

## T1 — Canary toolchain
Dimostrare che la toolchain fissata produce un ELF freestanding x86-64.
Verifiche: ELF64; machine x86-64; no INTERP; simbolo globale funzione
`_start`; entry point uguale all'indirizzo di `_start`; sezione `.text`;
nessun LOAD contemporaneamente W ed E. Non dimostra il futuro layout Limine.

**Gate M0:** T1 deve passare con versioni esatte registrate.
La versione candidata è in `toolchain/versions.mk`; resta Proposed fino
all'approvazione del fondatore.

### Controllo negativo T1 — entry point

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

**Gate M0:** T2 deve essere eseguibile e superato.

## T3 — Boot positivo QEMU
Gate M1: boot Limine reale, marcatori seriali ordinati, timeout ed exit status host-side definiti. L'harness usa il dispositivo QEMU `isa-debug-exit` su x86-64; non presume semihosting. Il marker positivo è `RADISHOS:BOOT:PASS` e il valore scritto alla porta di test produce exit status host 33. **Esito CI 21-12-2026: PASS** sul commit `862f0158539b2e3c3fb78fe35f386e124cd7da02` (push run 50770662427 e PR run 50770669616). Il percorso QEMU verificato è BIOS; l'ISO è ibrida BIOS/UEFI, ma il boot UEFI non è stato testato.

## T4 — Boot negativo controllato
Gate M1: build di test con errore intenzionalmente iniettato; il log deve contenere `RADISHOS:BOOT:FAIL:INJECTED` e QEMU deve terminare con exit status host 35. Questo controlla la capacità dell'harness di riconoscere un fallimento, non simula una corruzione del protocollo o un rifiuto del bootloader. **Esito CI 21-12-2026: PASS** sul commit `862f0158539b2e3c3fb78fe35f386e124cd7da02` (exit status 35 e marker atteso).

## T5 — Gestione controllata eccezione
Gate M2: dipende da IDT ed eccezioni. Resta nella baseline T1–T5, ma non è
gate M0/M1 salvo modifica esplicita della roadmap.

## Automazione CI
`.github/workflows/build.yml` esegue T1–T4 su PR verso `main`, push sui branch configurati e avvio manuale. Log, versioni pacchetto, ELF, ISO e log seriali sono conservati come artifact per 30 giorni. La CI è informativa finché non viene approvato uno status check obbligatorio. T5 resta fuori dalla CI M1 perché dipende da IDT/eccezioni in M2.

## Allocazione
| Test | Definizione | Gate | Stato |
| --- | --- | --- | --- |
| T1 | M0 | M0 obbligatorio | PASS sul commit bc11ae1425a7ff29264f210e23ea790892ec81ee; ripetere sul commit finale documentale |
| T2 | M0 | M0 obbligatorio | PASS sul commit bc11ae1425a7ff29264f210e23ea790892ec81ee; ripetere sul commit finale documentale |
| T3 | M0/M1 | M1 | BIOS/QEMU PASS nel Blocco 4; regressione dopo Blocco 5 in verifica |
| T4 | M0/M1 | M1 | PASS nel Blocco 4; regressione dopo Blocco 5 in verifica |
| T5 | M0/M2 | M2 | Dipende da IDT/eccezioni |

## Evidenze precedenti
Il canary ha superato T1 e T2 in precedenti ambienti con Clang/LLD 17.0.0
e 17.0.6. Sono prove storiche, non approvano 23.1.8 e non chiudono i gate.
T3 e T4 hanno evidenza PASS storica sul commit `862f0158539b2e3c3fb78fe35f386e124cd7da02` (BIOS/QEMU). Tale prova non copre le successive modifiche del Blocco 5: la regressione sul commit corrente deve essere verificata separatamente. T5 non è eseguito perché dipende da IDT/eccezioni in M2.


## Evidenze M1 — Blocco 4

L'implementazione T3/T4 è stata eseguita con esito positivo nelle due run CI sul commit `862f0158539b2e3c3fb78fe35f386e124cd7da02`: push 50770662427 e pull_request 50770669616, entrambe SUCCESS. L'artifact `radishos-m1-boot-evidence` (ID 17424396657) conserva log seriali, ELF e ISO. La CI resta informativa e T5 resta assegnato a M2.


## Test host libk — supporto M1

`make test-libk` esegue test host isolati per `kstrcmp`, `kstrlen`,
`kmemcpy`, `kmemset` e `kmemcmp`. Questo target non modifica la baseline
T1–T5 approvata dal fondatore e non sostituisce test sul kernel avviato.

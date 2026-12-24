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
La versione ufficiale iniziale LLVM/Clang/LLD 23.1.8 è Accepted in ADR 0013 e fissata in `toolchain/versions.mk`.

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
Gate M1: boot Limine reale, marcatori seriali ordinati, timeout ed exit status host-side definiti. L'harness usa `isa-debug-exit` su x86-64. Il marker positivo è `RADISHOS:BOOT:PASS` e produce exit status host 33. **Esito CI 22-12-2026: PASS** sul commit `3ee032cc3c91d5ab05bbc20a5245db45d3461d3b` (push 51031023831 e PR 51031038875), sia BIOS sia UEFI tramite OVMF CODE/VARS 4 MiB e CPU QEMU `qemu64`.

## T4 — Boot negativo controllato
Gate M1: build di test con errore intenzionalmente iniettato; il log deve contenere `RADISHOS:BOOT:FAIL:INJECTED` e QEMU deve terminare con exit status host 35. Questo controlla la capacità dell'harness di riconoscere un fallimento, non simula una corruzione del protocollo o un rifiuto del bootloader. **Esito CI 22-12-2026: PASS** sul commit `3ee032cc3c91d5ab05bbc20a5245db45d3461d3b` (BIOS, exit status 35 e marker atteso).

## T5 — Gestione controllata eccezione
Gate M2: dipende da IDT ed eccezioni. Resta nella baseline T1–T5, ma non è
gate M0/M1 salvo modifica esplicita della roadmap.

## Automazione CI
`.github/workflows/build.yml` esegue T1–T4 su PR verso `main`, push sui branch configurati e avvio manuale. Log, versioni pacchetto, ELF, ISO e log seriali sono conservati come artifact per 30 giorni. La CI è informativa finché non viene approvato uno status check obbligatorio. T5 resta fuori dalla CI M1 perché dipende da IDT/eccezioni in M2.

## Allocazione
| Test | Definizione | Gate | Stato |
| --- | --- | --- | --- |
| T1 | M0 | M0 obbligatorio | PASS nel workflow push/PR sul commit `3ee032cc3c91d5ab05bbc20a5245db45d3461d3b` |
| T2 | M0 | M0 obbligatorio | PASS: due build pulite con hash identici sul commit verificato `3ee032cc3c91d5ab05bbc20a5245db45d3461d3b` |
| T3 | M0/M1 | M1 | PASS BIOS e UEFI/OVMF nel workflow push/PR sul commit verificato |
| T4 | M0/M1 | M1 | PASS BIOS nel workflow push/PR sul commit verificato |
| T5 | M0/M2 | M2 | Dipende da IDT/eccezioni |

## Evidenze precedenti
Il canary ha superato T1 e T2 in precedenti ambienti con Clang/LLD 17.0.0
e 17.0.6. Sono prove storiche, non approvano 23.1.8 e non chiudono i gate.
T3 e T4 hanno evidenza PASS aggiornata sul commit `3ee032cc3c91d5ab05bbc20a5245db45d3461d3b`; T3 include BIOS e UEFI/OVMF. T5 non è eseguito perché dipende da IDT/eccezioni in M2.


## Evidenze M1 — Blocco 4

L'implementazione T3/T4 è stata eseguita con esito positivo nelle due run CI sul commit `862f0158539b2e3c3fb78fe35f386e124cd7da02`: push 50770662427 e pull_request 50770669616, entrambe SUCCESS. L'artifact `radishos-m1-boot-evidence` (ID 17424396657) conserva log seriali, ELF e ISO. La CI resta informativa e T5 resta assegnato a M2.


## Test host libk — supporto M1

`make test-libk` esegue test host isolati per `kstrcmp`, `kstrlen`,
`kmemcpy`, `kmemset` e `kmemcmp`. Questo target non modifica la baseline
T1–T5 approvata dal fondatore e non sostituisce test sul kernel avviato.

## Evidenze M5 — 2026-12-24

**Esito CI: PASS** su commit `8e48fb5a` (branch `arena/ced9c1c3-radishos`,
workflow_dispatch di entrambi i workflow):

- `Build and reproducibility` (run 51655307887): tutti i passaggi
  successo — `make check-format`, T1 (`all verify`), step dedicato
  `M5 userland and initrd` (`make userland initrd`), `boot-kernel
  verify-boot verify-boot-negative test-libk test-initrd`,
  readelf 23.1.8, controlli negativi, build riproducibile e
  `make qemu-test` (runner con marker M5 completi, virtio-blk-pci
  con `disable-legacy=on`, immagine pattern, caso `positive-nodrive`
  con `RADISHOS:M5:VIRTIO:ABSENT`, UEFI con OVMF, negativi).
- `RadishOS M2 CPU and interrupt tests` (run 51655311025): tutti i
  passaggi successo (policy toolchain, QEMU BIOS/UEFI, stub GDB).

Evidenza locale (stesso albero): `make test` e la batteria completa
(`check-format all verify userland initrd boot-kernel verify-boot
verify-negative verify-boot-negative test-libk test-initrd
test-toolchain`) exit 0; `tools/test-reproducible-build.sh` PASS;
`qemu-test-local.sh` ALL PASS su tre run consecutivi con marker
`RADISHOS:M5:*` completi fino a `RADISHOS:M5:VIRTIO:PASS` e
`RADISHOS:BOOT:PASS` (exit 33), negativi exit 35.

Limite documentato: i log/artefatti GitHub di questo sandbox non
possono essere scaricati (host blob non raggiungibile); le evidenze
CI sono le conclusioni di run/job/step via API e gli artefatti
rimangono disponibili sulla run GitHub.

## M5 audit supplementare — validata sul branch head finale

Il successivo audit del codice ha aggiunto test kernel negativi ELF in `tests/kernel/test_usermode.c`: bad magic, tabella program-header troncata, filesz > memsz, segmento fuori dall'immagine, due PT_LOAD byte-disjoint che condividono una pagina, entry point fuori dai segmenti eseguibili, assenza di PT_LOAD e violazione del null guard. La suite emette `RADISHOS:M5:ELF_REJECT:PASS`. Il test `RADISHOS:M5:ABORT_CLEANUP:PASS` crea un processo non avviato, mappa una pagina e verifica che abort/destroy rilasci address space, pagine e task.

I test capability aggiuntivi verificano derivazione a diritti identici rifiutata, diritti compatibili con il tipo di oggetto, trasferimento IPC che riduce strettamente i diritti e ritiro permanente degli slot al limite generazionale. La suite emette `RADISHOS:M5:CAP_TYPES:PASS`. I test DMA verificano anche che il descrittore resti un tombstone stabile dopo free e che submit/direction check su un puntatore stale falliscano senza dereferenziare memoria liberata.

`tools/qemu-boot-test.sh` richiede ora gli stessi marker M5 per BIOS e UEFI; il caso UEFI senza disco richiede `RADISHOS:M5:VIRTIO:ABSENT`. Il test host `tests/integration/test_mkinitrd.py`, eseguito da `make test-initrd`, verifica archivio deterministico, parsing, nomi traversal/duplicati/conflitti, alias output/input e limite 64 MiB. Queste nuove asserzioni e correzioni sono state eseguite e superate dalla matrice CI push/PR sul branch head finale `afe04113e59f1610d0e2a4e8f65278f4ac0e8a95`; le evidenze dettagliate sono in `docs/roadmap/m5-userspace.md`.


## M5 — closeout finale sul branch head `afe04113e59f1610d0e2a4e8f65278f4ac0e8a95`

La matrice finale è PASS su entrambi gli eventi:
- Build/host/BIOS/UEFI push: run 51672483246 — SUCCESS.
- Build/host/BIOS/UEFI pull request: run 51672489290 — SUCCESS.
- Regressioni M2–M4 push: run 51672483248 — SUCCESS.
- Regressioni M2–M4 pull request: run 51672489329 — SUCCESS.

Il job M1 esegue `make userland initrd`, `make test-initrd` e `make qemu-test`. I log BIOS push e PR sono stati scaricati e ispezionati: entrambi contengono la catena M5 completa fino a `RADISHOS:M5:VIRTIO:PASS` e `RADISHOS:BOOT:PASS`, oltre ai casi no-device, negativi ELF/fault, boot failure e UEFI/OVMF. UEFI verifica la suite M5 applicabile e `RADISHOS:M5:VIRTIO:ABSENT` perché non viene collegato un disco in quel caso. Gli artifact e i relativi SHA-256 sono registrati nel closeout della roadmap M5.

La CI ha usato LLVM/Clang/LLD 23.1.8. I soli warning rilevati sono avvisi di deprecazione Node.js del runtime GitHub Actions, non warning del compilatore né errori del kernel. QEMU/OVMF non certifica hardware fisico; le limitazioni DMA/IOMMU, VirtIO modern-only, polling single-CPU e framework driver differito restano esplicite.

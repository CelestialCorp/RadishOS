# ADR 0010 — Harness di test host-side e QEMU

- **Stato:** Accepted per la baseline e i gate M0/M1/M2.
- **Milestone:** M0 (contratto); M1–M2 (test).
- **Autorità:** baseline T1–T5 approvata dal fondatore; gate M0 T1/T2 formalizzati con l'autorizzazione di chiusura M0 del 2026-12-22.

## Contesto

La strategia T1–T5 definisce famiglie di test e dipendenze. I dettagli del runner devono rendere i risultati osservabili e riproducibili.

## Decisione

T1 e T2 sono criteri obbligatori di uscita M0. T1 deve dimostrare la produzione e la verifica dell'ELF freestanding con il pin ufficiale LLVM/Clang/LLD 23.1.8. T2 deve dimostrare due build pulite riproducibili sullo stesso commit e ambiente fissato, con hash identici.

T3 e T4 sono criteri M1 e non bloccano M0. T5 è criterio M2, subordinato a IDT/eccezioni.

La CI M0 deve eseguire T1/T2 sul commit candidato alla chiusura e conservare log, versioni e hash. Un'esecuzione CI non riuscita o assente non è PASS.

## Implementazione

Ogni test registra comando, versione strumenti, timeout, exit code, log, hash degli artefatti e marker attesi. Su x86-64 QEMU, il percorso di uscita host-side deve usare un dispositivo supportato dalla macchina emulata, non presumere semihosting.

## Allocazione

- T1: ELF canary e controlli positivi/negativi.
- T2: due build pulite e confronto deterministico.
- T3: boot positivo QEMU BIOS e UEFI/OVMF, assegnato a M1.
- T4: percorso negativo controllato BIOS con errore kernel iniettato, assegnato a M1.
- T5: eccezione controllata, assegnato a M2 perché dipende da IDT/eccezioni.

## Questioni aperte

- Status checks obbligatori per la protezione di `main`; la CI resta informativa finché non vengono configurati esplicitamente.
- Estensione futura della matrice a hardware fisico, non coperta da QEMU/OVMF.
- Distinzione tra test di regressione del kernel e test della capacità dell'harness di riconoscere un fallimento.

## Conseguenze

T1/T2 sono gate M0; T3/T4 non sono gate M0. Le prove T3/T4 storiche non dimostrano automaticamente la correttezza di commit successivi. La CI resta informativa finché la policy GitHub non richiede esplicitamente gli status check.

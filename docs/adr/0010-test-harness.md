# ADR 0010 — Harness di test host-side e QEMU

- **Stato:** Proposed per i dettagli di implementazione; baseline T1–T5 approvata.
- **Milestone:** M0 (contratto); M1–M2 (test).
- **Autorità:** la baseline T1–T5 è approvata; questo ADR non amplia i gate approvati.

## Contesto

La strategia T1–T5 definisce famiglie di test e dipendenze. I dettagli del runner devono rendere i risultati osservabili e riproducibili.

## Proposta

Ogni test registra comando, versione strumenti, timeout, exit code, log, hash degli artefatti e marker attesi. Su x86-64 QEMU, il percorso di uscita host-side deve usare un dispositivo supportato dalla macchina emulata, non presumere semihosting.

## Allocazione

- T1: ELF canary e controlli positivi/negativi.
- T2: due build pulite e confronto deterministico.
- T3: boot positivo QEMU, assegnato a M1.
- T4: percorso negativo controllato, assegnato a M1.
- T5: eccezione controllata, assegnato a M2 perché dipende da IDT/eccezioni.

## Questioni aperte

- Gate formale M0 per T1/T2 e relativa approvazione.
- Versioni QEMU/firmware normative e matrice BIOS/UEFI.
- Politica per artefatti, retention e status checks obbligatori.
- Distinzione tra test di regressione del kernel e test della capacità dell'harness di riconoscere un fallimento.

## Conseguenze

Le prove T3/T4 storiche non dimostrano automaticamente la correttezza di commit successivi. La CI resta informativa finché la policy GitHub non richiede esplicitamente gli status check.

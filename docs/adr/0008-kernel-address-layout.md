# ADR 0008 — Layout degli indirizzi kernel

- **Stato:** Proposed.
- **Milestone:** M0 (contratto); M1 (implementazione boot).
- **Autorità:** proposta tecnica non approvata dal fondatore.

## Contesto

La prima immagine Limine nel branch di lavoro usa un ELF higher-half non rilocabile. Il layout deve rispettare la revisione del protocollo effettivamente adottata e distinguere indirizzi virtuali, load address e HHDM.

## Proposta

Valutare per il primo kernel un'immagine collegata direttamente nella higher half, con base virtuale proposta 0xffffffff80000000, senza relocation slide iniziale.

## Vincoli di verifica

- Validare VMA/LMA e program header rispetto alla specifica Limine fissata.
- Non assumere un offset HHDM costante.
- Evitare segmenti RWX.
- Verificare NX e permessi effettivi.
- Non riutilizzare memoria reclaimable prima di aver consumato o copiato le strutture necessarie.

## Alternative

Kernel rilocabile con slide e altre disposizioni supportate dal protocollo selezionato.

## Conseguenze

La proposta resta distinta dall'implementazione presente. La scelta finale richiede approvazione esplicita e test sull'immagine reale.

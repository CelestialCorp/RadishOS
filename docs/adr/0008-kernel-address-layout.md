# ADR 0008 — Layout degli indirizzi kernel

- **Stato:** Accepted.
- **Milestone:** M0 (contratto); M1 (implementazione boot).
- **Autorità:** decisione approvata nell'ambito dell'autorizzazione di chiusura M0 del 2026-12-22.

## Contesto

La prima immagine Limine nel branch di lavoro usa un ELF higher-half non rilocabile. Il layout deve rispettare la revisione del protocollo effettivamente adottata e distinguere indirizzi virtuali, load address e HHDM.

## Decisione

Il primo kernel RadishOS usa un ELF64 non rilocabile collegato direttamente nella higher half, con base virtuale `0xffffffff80000000` e senza relocation slide iniziale. Il contratto è limitato al primo percorso di boot x86-64 con Limine base revision 6.

## Vincoli di verifica

- Validare VMA/LMA e program header rispetto alla specifica Limine fissata.
- Non assumere un offset HHDM costante.
- Evitare segmenti RWX.
- Verificare NX e permessi effettivi.
- Non riutilizzare memoria reclaimable prima di aver consumato o copiato le strutture necessarie.

## Alternative

Kernel rilocabile con slide e altre disposizioni supportate dal protocollo selezionato.

## Conseguenze

Il linker script M1 implementa questa decisione. Il contratto resta soggetto a test continui su program header, permessi, HHDM e memory map; una futura relocation slide richiede un ADR sostitutivo.

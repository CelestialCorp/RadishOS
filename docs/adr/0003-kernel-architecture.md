# ADR 0003 — Stile dell'architettura kernel

- **Stato:** Open.
- **Milestone:** M0 (principi); M2–M6 (decisioni implementative).
- **Autorità:** nessuna scelta approvata.

## Contesto

La struttura prevista contiene un kernel con sottosistemi architetturali e aree future per servizi, driver, IPC e capability. La struttura delle directory non dimostra uno stile architetturale.

## Decisione

Nessuna decisione sul modello monolitico, microkernel o ibrido è registrata da questo ADR.

## Alternative da valutare

- Kernel monolitico modulare.
- Microkernel con servizi in user-space.
- Architettura ibrida con confini di privilegio selettivi.

## Criteri di valutazione

Valutare isolamento effettivo, complessità, prestazioni IPC, affidabilità dei driver, costo di sviluppo e possibilità di testare i confini. Non scegliere in base a etichette o preferenze non misurate.

## Conseguenze

La collocazione generale dei driver resta Deferred in ADR 0006. Le specifiche di confine descrivono responsabilità concettuali, non una decisione definitiva.

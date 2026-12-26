# ADR 0001 — Obiettivi e non-obiettivi del progetto

- **Stato:** Accepted per l'ambito iniziale.
- **Milestone:** M0.
- **Autorità:** ambito iniziale approvato nell'autorizzazione di chiusura M0 del 2026-12-22.

## Contesto

RadishOS è un progetto sperimentale di sistema operativo x86-64. La roadmap prevede un percorso incrementale dal boot fino a servizi, applicazioni e funzionalità avanzate.

## Decisione

RadishOS è un progetto sperimentale di sistema operativo inizialmente destinato a x86-64, sviluppato per milestone incrementali. Ogni milestone deve distinguere risultato osservabile, funzionalità fuori ambito, prerequisiti, criteri di accettazione ed evidenze richieste. Le funzionalità pianificate non devono essere presentate come implementate.

Non descrivere funzionalità pianificate come già implementate. Non promettere compatibilità POSIX generale, sicurezza DMA hardware o supporto hardware non verificato.

## Questioni aperte

- Quali obiettivi di prodotto e casi d'uso hanno priorità dopo il primo ambiente user-space.
- Quali piattaforme hardware, oltre al target iniziale x86-64, sono eventualmente desiderate.

## Conseguenze

Questa decisione non seleziona un modello kernel, un set API native o una politica di compatibilità ulteriore rispetto agli ADR approvati. Casi d'uso e priorità di prodotto oltre il primo percorso di boot restano aperti e non bloccano M0.

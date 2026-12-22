# ADR 0001 — Obiettivi e non-obiettivi del progetto

- **Stato:** Proposed.
- **Milestone:** M0.
- **Autorità:** proposta tecnica; non ancora approvata dal fondatore.

## Contesto

RadishOS è un progetto sperimentale di sistema operativo x86-64. La roadmap prevede un percorso incrementale dal boot fino a servizi, applicazioni e funzionalità avanzate.

## Proposta

Mantenere gli obiettivi e i non-obiettivi in un documento versionato e verificabile. Ogni milestone deve distinguere risultato osservabile, funzionalità fuori ambito, prerequisiti, criteri di accettazione ed evidenze richieste.

Non descrivere funzionalità pianificate come già implementate. Non promettere compatibilità POSIX generale, sicurezza DMA hardware o supporto hardware non verificato.

## Questioni aperte

- Quali obiettivi di prodotto e casi d'uso hanno priorità dopo il primo ambiente user-space.
- Quali piattaforme hardware, oltre al target iniziale x86-64, sono eventualmente desiderate.

## Conseguenze

Questa proposta non seleziona un modello kernel, un set API, una licenza o una politica di compatibilità ulteriore rispetto alle decisioni già approvate.

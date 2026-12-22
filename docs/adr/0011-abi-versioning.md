# ADR 0011 — Versionamento ABI

- **Stato:** Deferred.
- **Milestone:** M0 (registrazione del rinvio); M5 (decisione e specifica).
- **Autorità:** nessuna ABI user-space approvata.

## Contesto

La roadmap prevede un'ABI nativa per syscall e componenti user-space. Definirne ora le strutture e le chiamate sarebbe prematuro prima di processi, user mode, IPC e loader.

## Decisione

Rinviare il disegno dell'ABI concreta a M5. M0 registra soltanto la necessità di versionamento e compatibilità esplicita.

## Questioni da risolvere in M5

- Identificatori e versioni ABI.
- Convenzione chiamate e gestione errori.
- Dimensioni, allineamento e compatibilità delle strutture.
- Evoluzione, negoziazione e comportamento in caso di versione non supportata.
- Separazione tra ABI kernel e API/libc user-space.

## Conseguenze

Non fissare ora numeri syscall, strutture binarie o promesse di stabilità. Ogni decisione concreta richiederà ADR e test dedicati.

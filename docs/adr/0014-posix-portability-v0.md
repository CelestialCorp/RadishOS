# ADR 0014 — Profilo di portabilità POSIX v0

- **Stato:** Accepted.
- **Data:** 2026-12-21
- **Autorità:** approvazione esplicita del fondatore.
- **Milestone:** M0 (profilo); M5+ (userland e implementazione).

## Contesto

RadishOS deve poter valutare la portabilità di applicazioni senza assumere l'obiettivo di una conformità POSIX generale. Un sottoinsieme arbitrario di API, non legato a requisiti applicativi e senza test semantici, sarebbe difficile da mantenere e da descrivere correttamente.

## Decisione approvata

Adottare un **profilo di portabilità v0 guidato dalle applicazioni**.

L'approvazione riguarda il metodo e il perimetro:
- le API sono selezionate in base alle applicazioni e alle dipendenze documentate;
- il comportamento dichiarato supportato deve essere implementato e testato;
- le differenze devono essere esplicite;
- il supporto di singole API non implica conformità POSIX complessiva.

## Limiti espliciti

Questa decisione non approva:
- una specifica edizione POSIX come obiettivo globale di conformità;
- un insieme fisso di API;
- certificazione o conformità generale;
- ABI user-space stabile prima delle decisioni dedicate.

## Conseguenze

- `docs/spec/posix-portability-v0.md` definisce il processo per selezionare e tracciare i requisiti.
- Le prime applicazioni di riferimento e la fonte normativa per ciascuna API restano da scegliere.
- Ogni API supportata deve avere test che verifichino la semantica, inclusi errori e limiti pertinenti.

## Riferimento

Approvazione del fondatore nel contesto di progetto RadishOS, 2026-12-19.

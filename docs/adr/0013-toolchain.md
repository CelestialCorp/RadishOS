# ADR 0013 — Toolchain LLVM/Clang + LLD

- **Stato:** Accepted in principle — famiglia approvata; versioni esatte da fissare.
- **Data:** 2026-12-19
- **Autorità:** approvazione esplicita del fondatore.
- **Milestone:** M0 (decisione e pinning); M1 (integrazione build).

## Contesto

RadishOS richiede una toolchain freestanding per il target iniziale x86-64. La scelta deve essere coerente tra sviluppo locale e CI e deve poter essere ripetuta senza dipendere implicitamente dalle versioni installate sull'host.

## Decisione approvata

Adottare **LLVM/Clang + LLD**. Le versioni esatte devono essere fissate.

Questa decisione approva la famiglia degli strumenti, non un numero di versione specifico, un'immagine container, un digest o un particolare sistema di distribuzione.

## Dettagli ancora aperti

- Versione esatta di LLVM/Clang e LLD.
- Distribuzione di riferimento e piattaforme host supportate.
- Metodo di pinning (pacchetto, container o altro) e relativa verifica d'integrità.
- Versione di `readelf` e degli strumenti host richiesti dai test.
- Procedura per aggiornare la toolchain senza perdere riproducibilità.

La proposta di registrare versione esatta, digest dell'ambiente e hash dell'artefatto è una raccomandazione tecnica da valutare, non una parte già approvata della decisione.

## Conseguenze

- Build e documentazione non devono usare implicitamente la versione Clang/LLD installata sull'host come versione ufficiale.
- T1 deve dimostrare che la toolchain fissata produce l'ELF freestanding atteso.
- T2 deve verificare la riproducibilità secondo la strategia di test approvata.
- Una sostituzione della famiglia LLVM/Clang + LLD richiede una nuova approvazione del fondatore.

## Evidenze

- Approvazione del fondatore nel contesto di progetto RadishOS, 2026-12-19.
- La presenza di Clang 17.0.0 e LLD 17.0.0 in un precedente ambiente di test è informazione ambientale, non pin approvato.

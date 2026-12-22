# RadishOS — istruzioni per agenti e contributori automatizzati

## Autorità e decisioni

- Il fondatore è l'autorità finale sulle priorità e sulle decisioni architetturali riservate.
- Le sei decisioni approvate sono riportate in `docs/roadmap/m0-foundation.md` e `docs/adr/README.md`. Non ampliarne il significato.
- Una proposta, un report, una convergenza tra agenti o una scelta implementativa non diventa una decisione approvata senza conferma esplicita del fondatore.
- Conservare la distinzione tra Accepted, Proposed, Deferred, Open e Superseded.

## Prima di intervenire

1. Leggere questo file e la documentazione pertinente in `docs/`.
2. Verificare branch, HEAD, diff e file esistenti prima di modificare.
3. Consultare `docs/adr/README.md` e gli ADR pertinenti.
4. Verificare milestone e dipendenze; non anticipare funzionalità di milestone future senza autorizzazione.
5. Se una decisione è aperta o ambigua, preparare alternative e impatto invece di inventare una scelta.

## Durante il lavoro

- Mantenere le modifiche piccole, incrementali e verificabili.
- Lavorare sul branch autorizzato; non modificare direttamente `main`.
- Non creare branch aggiuntivi senza una necessità tecnica concreta.
- Non eseguire merge, modifiche a permessi o operazioni distruttive senza autorizzazione esplicita.
- Non introdurre codice di terze parti senza provenienza, versione, licenza e hash documentati.
- Non introdurre stub che dichiarano funzionalità non implementate.
- Non confondere ownership logica, isolamento di processo e isolamento DMA hardware.

## Verifiche e prove

- Eseguire i controlli pertinenti alle modifiche e registrare comando, ambiente, exit code e output rilevante.
- Non dichiarare test/build superati se non sono stati eseguiti e verificati sul commit indicato.
- Distinguere prove correnti da prove storiche; una prova su un commit precedente non certifica commit successivi.
- Registrare versioni degli strumenti, hash degli artefatti, log e limiti dei test.
- Un workflow in queued, pending o in progress non è PASS.
- Un build verde non equivale a una revisione di sicurezza.

## Documentazione e coordinamento

- Aggiornare README, indice documentazione, ADR e changelog insieme alle modifiche pertinenti.
- Notion contiene roadmap, decisioni, incarichi e revisioni; GitHub è la fonte canonica per codice, file e risultati CI.
- Riportare problemi aperti, assunzioni, decisioni richieste e prossimi passi.
- Non marcare milestone o deliverable Done senza criteri di accettazione e prove.

## Licenza

La licenza dei materiali originali RadishOS è BSD-2-Clause; consultare `LICENSE` e ADR 0016. I componenti terzi mantengono licenze e obblighi propri. Non attribuire automaticamente BSD-2-Clause a codice, strumenti, firmware o artefatti upstream.

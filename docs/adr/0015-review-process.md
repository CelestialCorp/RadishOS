# ADR 0015 — Processo di review e protezione di main

- **Stato:** Accepted per i principi approvati; dettagli operativi descritti come policy di progetto.
- **Data:** 2026-12-21
- **Autorità:** decisione del fondatore del 2026-12-19; verifica tecnica della ruleset il 2026-12-21.
- **Milestone:** M0.

## Contesto

RadishOS richiede revisioni tracciabili senza rendere impraticabile il flusso quando il fondatore è l'unico maintainer attivo. La decisione approvata prevede tre esiti di review e la protezione di `main` prima dello sviluppo condiviso.

## Decisione approvata

Adottare tre esiti di review:
1. **Approve:** la modifica è accettabile nel perimetro esaminato.
2. **Request changes:** sono richieste correzioni prima dell'integrazione.
3. **Comment:** osservazioni o domande che non costituiscono da sole approvazione né richiesta bloccante.

Proteggere `main` e usare Pull Request per le integrazioni. I dettagli operativi di seguito descrivono il processo corrente e possono essere rafforzati senza cambiare questi principi.

## Processo operativo

- Ogni modifica condivisa entra in `main` tramite Pull Request.
- La PR deve descrivere scopo, file interessati, decisioni coinvolte, test eseguiti e limiti noti.
- I reviewer scelgono uno dei tre esiti e motivano l'esito con commenti verificabili.
- Una richiesta di modifica deve essere risolta con una correzione oppure con una risposta motivata e una risoluzione esplicita della conversazione da parte del reviewer.
- I commenti informativi non bloccano da soli l'integrazione, ma le domande sostanziali devono ricevere risposta.
- L'autore della PR deve controllare diff finale, risultati dei test e conversazioni risolte prima dell'integrazione.
- Se il fondatore è l'unico reviewer disponibile, il repository non richiede un'approvazione indipendente obbligatoria. L'autore deve comunque eseguire e registrare un'autorevisione. Quando saranno disponibili reviewer indipendenti, è raccomandata una review esterna per modifiche architetturali o di sicurezza.
- Nessun esito di review sostituisce test automatici o prove tecniche.

## Configurazione GitHub verificata

Alla data 2026-12-21, la ruleset attiva per `refs/heads/main`:
- richiede Pull Request;
- richiede risoluzione delle conversazioni;
- richiede cronologia lineare;
- impedisce cancellazione del branch e force push;
- non richiede approvazioni (conteggio richiesto: 0);
- non richiede status checks;
- non prevede bypass actor.

La configurazione attuale è coerente con un progetto con un solo maintainer: la PR è obbligatoria, ma non viene imposto un numero di approvazioni che potrebbe bloccare l'autore unico. Gli status checks potranno essere resi obbligatori quando esisterà una CI stabile e verificata.

## Limiti

Questa ADR non dichiara che CI sia già presente, non dichiara che i test siano eseguiti automaticamente e non richiede approvazione indipendente obbligatoria. Ogni modifica a queste condizioni deve essere documentata e verificata sulla ruleset attiva.

# Profilo di portabilità POSIX v0

- **Stato:** specifica di processo approvata nel perimetro descritto; nessuna conformità POSIX generale dichiarata.
- **Milestone:** definizione in M0; implementazione e test quando esisteranno userland e applicazioni.

## Obiettivo

Definire come RadishOS valuterà la portabilità delle applicazioni senza promettere conformità completa a POSIX o implementare API prive di un caso d'uso.

La decisione approvata dal fondatore è un **profilo di portabilità v0 guidato dalle applicazioni**. Il profilo non è una certificazione, non è una dichiarazione di conformità a una versione specifica di POSIX e non garantisce che un'applicazione POSIX arbitraria possa essere compilata o eseguita.

## Regole del profilo

1. Ogni API o comportamento POSIX viene introdotto in risposta a un'applicazione concreta o a una dipendenza documentata.
2. Ogni requisito deve indicare applicazione/uso, API richiesta, semantica osservabile, milestone, test e stato.
3. Preferire un sottoinsieme coerente e documentato a stub che restituiscono successo senza rispettare la semantica.
4. Non dichiarare supportata un'API finché esistono implementazione e test che coprono il comportamento promesso.
5. Le differenze intenzionali rispetto alla semantica attesa devono essere documentate e non nascoste dietro nomi compatibili.
6. La compatibilità deve essere valutata per applicazione e versione; il supporto di una singola API non implica supporto dell'intera famiglia POSIX.
7. Le API native RadishOS possono esistere accanto al profilo di portabilità, ma i confini e le conversioni devono essere espliciti.

## Registro di compatibilità

Il registro sarà mantenuto in forma tabellare quando verranno selezionate le prime applicazioni. Ogni riga dovrà includere:

| Campo | Significato |
| --- | --- |
| Applicazione e versione | Caso d'uso che motiva il requisito. |
| API/semantica | Funzione, costante, struttura o comportamento richiesto. |
| Fonte normativa | Sezione della specifica POSIX pertinente, se applicabile. |
| Stato | Candidate, Planned, Implemented, Tested, Unsupported o Rejected. |
| Milestone | Milestone prevista per l'implementazione. |
| Test | Test positivo, negativo e di regressione pertinenti. |
| Limitazioni | Differenze e condizioni non supportate. |

Gli stati non equivalgono a conformità formale. In particolare, `Implemented` senza test non significa `Tested`.

## Fuori ambito

- Conformità POSIX completa o certificazione.
- Compatibilità binaria automatica con distribuzioni Linux/BSD.
- Implementazione preventiva di tutte le API POSIX.
- Promessa di un ABI stabile prima della milestone M5 e dell'ADR ABI dedicato.

## Criteri di accettazione per ogni nuova API

- [ ] Esiste almeno un'applicazione o una dipendenza concreta che la richiede.
- [ ] La semantica richiesta è descritta, incluse condizioni di errore e casi limite rilevanti.
- [ ] La fonte normativa o la motivazione applicativa è collegata.
- [ ] Il comportamento implementato è testato.
- [ ] Le differenze e le limitazioni sono visibili agli sviluppatori.
- [ ] Il registro di compatibilità è aggiornato.

## Questioni aperte

- Quali saranno le prime applicazioni di riferimento.
- Quale edizione POSIX sarà usata come fonte normativa primaria per ciascuna API.
- Quale sottoinsieme minimo sarà necessario per la prima applicazione user-space.

Queste questioni non cambiano la decisione approvata: il profilo resta guidato dalle applicazioni e non costituisce conformità generale.

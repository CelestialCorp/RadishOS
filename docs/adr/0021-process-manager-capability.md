# ADR 0021 - Capability PROCESS_MANAGER per la creazione di processi

- **Stato:** Accepted
- **Milestone:** M6, blocco 1
- **Data:** 2026-12-25
- **Autorità:** decisione approvata per il modello capability PROCESS_MANAGER; il bootstrap e la syscall restano fuori perimetro

## Contesto

M5 introduce oggetti capability tipizzati, diritti per tipo, derivazione riduttiva e revoca ricorsiva (ADR 0004). M6 prevede il lifecycle dei processi e dei servizi, ma il contratto per una authority kernel-owned che autorizzi la creazione di processi non era ancora formalizzato.

Questo ADR prepara esclusivamente il modello capability. Non implementa ancora `RADISH_SYSCALL_PROCESS_SPAWN`, non modifica la syscall, e non concede capability process-manager a init o al Supervisor.

## Decisione

1. L'oggetto capability `RADISH_OBJECT_PROCESS_MANAGER` usa il valore ABI `3`.
2. Il diritto `RADISH_RIGHT_SPAWN` identifica la creazione di processi ed usa il bit `0x1`.
3. `RADISH_RIGHT_SPAWN` e `RADISH_RIGHT_SEND` condividono il bit numerico `0x1`, ma il significato è determinato dal tipo dell'oggetto: su ENDPOINT il bit è SEND; su PROCESS_MANAGER il bit è SPAWN.
4. I diritti ammessi sono:
   - ENDPOINT: SEND, RECV, DELEGATE;
   - DEVICE: QUERY, DELEGATE;
   - PROCESS_MANAGER: SPAWN, DELEGATE.
5. `RADISH_RIGHT_DELEGATE` resta `0x8` e `RADISH_RIGHT_MASK` resta `0x0f`. Nessun nuovo bit capability globale viene introdotto.
6. Le combinazioni fuori dalla matrice per tipo sono invalidi per root e derivazione.
7. La derivazione resta strettamente riduttiva. Una root PROCESS_MANAGER con SPAWN | DELEGATE può derivare SPAWN da sola.
8. Revoca e lifetime restano quelli definiti da ADR 0004: revoca ricorsiva del sottoalbero, handle stale invalidi e nessun revival.
9. PROCESS_MANAGER non è creabile da una syscall user-space generica. La sua creazione appartiene al kernel e a futuri percorsi bootstrap o di servizio espliciti.
10. Nessuna concessione del nuovo tipo a init o al Supervisor è effettuata in questo blocco.
11. Bootstrap, concessione capability e implementazione della syscall `PROCESS_SPAWN` sono esplicitamente differiti al blocco successivo. La revisione conclusiva prepara solo il modello capability.

## Conseguenze

## Stato di implementazione M6

- `RADISH_SYSCALL_PROCESS_SPAWN` è implementata al slot ABI 16.
- `RADISH_SYSCALL_PROCESS_WAIT` è implementata al slot ABI 17.
- Il kernel concede PROCESS_MANAGER a init e al Supervisor tramite un
  oggetto kernel-owned minimo; gli altri servizi non ricevono SPAWN.

- Il kernel può rappresentare e validare authority di processo senza introdurre una nuova variante globale del bitmask.
- La semantica di SPAWN dipende dal tipo della capability e non può essere confusa con SEND all'esterno del modello tipizzato.
- La successiva implementazione di PROCESS_SPAWN dovrà richiedere una capability PROCESS_MANAGER con SPAWN e non potrà creare process-manager mediante endpoint create o altre syscall generiche.
- Non viene ampliato il perimetro delle decisioni M5 o dell'architettura M6 approvate retroattivamente.

## Alternative considerate

- Nuovo bit globale SPAWN (`0x10`): rifiutato perché avrebbe modificato `RADISH_RIGHT_MASK` e introdotto un bit capability globale non necessario.
- SPAWN come diritto di DEVICE o ENDPOINT: rifiutato perché il diritto è specifico di PROCESS_MANAGER.
- Un solo diritto numerico condiviso SEND/SPAWN trattato come identità globale: rifiutato; il tipo dell'oggetto determina il significato.
- Implementazione immediata della syscall PROCESS_SPAWN: rinviata al blocco successivo.

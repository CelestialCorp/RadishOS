# M0 — Fondazioni

**Stato:** in lavorazione. Questo documento definisce deliverable e criteri verificabili; non dichiara M0 completata.

## Obiettivo

Stabilire i contratti architetturali e di sviluppo necessari per iniziare M1 senza trasformare proposte tecniche o accordi tra agenti in decisioni approvate dal fondatore.

M0 produce specifiche, decisioni tracciate, policy di sviluppo e criteri di test. Non richiede ancora un kernel avviabile.

## Decisioni approvate dal fondatore

Le seguenti decisioni sono approvate nei limiti qui riportati:

1. **Toolchain:** LLVM/Clang + LLD; le versioni esatte devono essere fissate. La famiglia è approvata, ma il numero di versione e il metodo concreto di distribuzione restano da determinare.
2. **Driver:** la scelta tra driver in kernel space e user space è rinviata a una valutazione dedicata. Non anticiparla in M0.
3. **IOMMU:** non è un blocco per M0–M4. I requisiti di sicurezza relativi all'IOMMU vanno definiti per M5.
4. **POSIX:** adottare un profilo di portabilità v0 guidato dalle applicazioni; ciò non equivale a conformità POSIX generale.
5. **Test:** T1–T5 costituiscono la base della strategia di test M0/M1. I singoli gate e le dipendenze devono essere esplicitati nella specifica dei test.
6. **GitHub review:** adottare tre esiti di review e proteggere `main` prima dello sviluppo condiviso. I nomi e i dettagli operativi dei tre esiti devono essere formalizzati senza alterare la decisione.

Questa lista è l'unico elenco di decisioni del fondatore riportato in questo documento. Le raccomandazioni degli agenti non sono approvazioni.

## Perimetro

### Deliverable M0

- Obiettivi, non-obiettivi e principi architetturali.
- Confini kernel/user space e responsabilità di alto livello.
- Specifica iniziale del processo di boot, con le scelte ancora aperte chiaramente marcate.
- Requisiti CPU x86-64 e modello iniziale degli indirizzi.
- Modello concettuale di ownership per dispositivi, IRQ, MMIO e DMA; le decisioni non approvate restano proposte.
- Strategia T1–T5 con criteri binari, prerequisiti, log e codici di uscita.
- Registro ADR che distingua approvato, proposto, rinviato e aperto.
- Regole di contribuzione, sicurezza, terze parti e stile.
- Allineamento tra documentazione e contenuto effettivo del repository.

### Fuori da M0

- Boot reale tramite Limine e output seriale/framebuffer: M1.
- IDT, eccezioni e interrupt: M2.
- PMM/VMM, paging gestito dal kernel, TLB e heap: M3.
- Processi, thread e scheduler: M4.
- User mode, syscall, IPC, capability, initrd e sicurezza DMA/IOMMU: M5.
- Servizi, VFS e device manager: M6.

## Criteri di uscita proposti

Questi criteri sono una proposta di consolidamento basata sulle revisioni tecniche; non ampliano le sei decisioni già approvate. M0 sarà pronta per approvazione del fondatore quando:

- [ ] Ogni documento M0 previsto nella struttura di progetto esiste e contiene requisiti verificabili, oppure è esplicitamente marcato come rinviato con motivazione.
- [ ] Ogni ADR effettivamente creato ha stato, contesto, decisione o motivazione del rinvio, conseguenze e riferimenti. I temi ADR pianificati ma non ancora creati sono identificati come tali.
- [ ] Le sei decisioni del fondatore sono riportate senza ampliamenti; ogni altra scelta è proposta o aperta.
- [ ] La toolchain ha versioni esatte fissate e un metodo ripetibile per installarle/verificarle.
- [ ] Il contratto Limine indica revisione di base, commit della specifica, richieste, layout, stato iniziale e requisiti di memoria.
- [ ] La proposta di usare T1 e T2 come gate M0 è approvata, ed entrambi sono eseguibili e superati in un ambiente dichiarato, con comandi, exit code, log e hash degli artefatti.
- [ ] T3–T5 sono assegnati a milestone coerenti con le dipendenze tecniche.
- [ ] La matrice IRQ/MMIO/DMA distingue robustezza, confinamento logico e isolamento hardware; non dichiara protezione DMA senza IOMMU.
- [ ] Le regole di review sono documentate e la protezione di `main` è attiva e verificata prima dello sviluppo condiviso.
- [ ] La documentazione descrive lo stato reale del repository, non la struttura futura come se fosse già implementata.

## Audit dei deliverable M0 rispetto alla struttura di progetto

La struttura di riferimento assegna a M0 anche documenti e policy di repository. Stato osservato dopo la tranche di formalizzazione:

| Deliverable M0 | Stato |
| --- | --- |
| README.md, AGENTS.md, .gitignore, .editorconfig | Presenti |
| LICENSE | Assente: scelta licenza aperta in ADR 0016; non creare file senza approvazione |
| CONTRIBUTING.md | Presente; collegato ad ADR 0015 |
| CODE_OF_CONDUCT.md | Presente |
| SECURITY.md | Presente; canale privato dipende dalle funzionalità GitHub disponibili |
| THIRD_PARTY.md | Presente; inventario iniziale, versioni tool ancora da fissare |
| CHANGELOG.md | Presente; sezione Unreleased |
| docs/spec/architecture.md | Presente; panoramica non vincolante |
| docs/spec/design-principles.md | Presente |
| docs/spec/kernel-boundaries.md | Presente; confini concettuali, architettura non decisa |
| docs/spec/device-ownership.md | Presente |
| docs/spec/boot-process.md | Presente; contratto proposto, scelte Limine/layout aperte |
| docs/spec/cpu-requirements.md | Presente come draft; baseline CPU ancora da approvare |
| docs/spec/error-handling.md | Presente come policy iniziale |
| docs/spec/memory-layout.md | Presente come proposta non approvata |
| docs/spec/testing-strategy.md | Presente |
| docs/development/coding-style.md | Presente; convenzioni iniziali |
| kernel/README.md e kernel/arch/x86_64/README.md | Presenti come descrizioni di perimetro |

I deliverable non sono tutti completi solo perché il file esiste: ogni documento conserva il proprio stato (draft, proposta, rinviato o approvato). Le ADR 0001–0005 e 0007–0008 restano temi da formalizzare; non inventare decisioni per riempire l'indice.

La licenza è l'unico deliverable root M0 intenzionalmente non creato: richiede una scelta esplicita del fondatore.

## Stato del repository e delle prove

Il canary freestanding è presente nel branch `feature/m1-kernel-canary`. È un artefatto host-side di verifica della pipeline compiler/linker, non un'immagine Limine e non prova un boot del kernel.

Verifica aggiornata del canary, eseguita il 21 dicembre 2026 sul contenuto del branch:
- Ambiente: Clang 17.0.0, LLD 17.0.0, GNU Make 4.4.1 e GNU readelf 2.44.
- `make clean && make && make verify`: exit code 0; `ELF verification: PASS`.
- Due build pulite in directory distinte hanno prodotto entrambe SHA-256 `e06665e75189de72ba83cb43e9a285affa7207ae674f104f8e60dc2bb92c2b9c`; `cmp` ha restituito exit code 0.
- Test negativo con linker entry temporaneamente impostato a `kernel_main`: `make verify` ha restituito exit code non-zero, correttamente.

Questi risultati dimostrano che i controlli aggiornati del canary funzionano nell'ambiente indicato. Non chiudono automaticamente i gate M0: la versione ufficiale LLVM/Clang/LLD e il metodo di pinning non sono ancora fissati, e la proposta di rendere T1/T2 gate M0 deve ancora essere approvata. Il risultato non dimostra il boot Limine higher-half.

QEMU non era disponibile nell'ambiente di verifica citato. T3, T4 e T5 restano non eseguiti. Il boot Limine reale non è stato dimostrato.

Non si riporta qui un conteggio statico dei commit ahead/behind: è un dato volatile e va rilevato dal confronto GitHub al momento della revisione.

## Regola di avanzamento

Ogni requisito passa a completato solo con una prova ripetibile. Un documento scritto, un report di agente o un commit non costituiscono da soli prova di build, boot o test.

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
- [ ] Ogni ADR ha stato, contesto, decisione o motivazione del rinvio, conseguenze e riferimenti.
- [ ] Le sei decisioni del fondatore sono riportate senza ampliamenti; ogni altra scelta è proposta o aperta.
- [ ] La toolchain ha versioni esatte fissate e un metodo ripetibile per installarle/verificarle.
- [ ] Il contratto Limine indica revisione di base, commit della specifica, richieste, layout, stato iniziale e requisiti di memoria.
- [ ] la proposta di usare T1 e T2 come gate M0 è approvata, ed entrambi sono eseguibili e superati in un ambiente dichiarato, con comandi, exit code, log e hash degli artefatti.
- [ ] T3–T5 sono assegnati a milestone coerenti con le dipendenze tecniche.
- [ ] La matrice IRQ/MMIO/DMA distingue robustezza, confinamento logico e isolamento hardware; non dichiara protezione DMA senza IOMMU.
- [ ] Le regole di review sono documentate e la protezione di `main` è attiva e verificata prima dello sviluppo condiviso.
- [ ] La documentazione descrive lo stato reale del repository, non la struttura futura come se fosse già implementata.

## Stato iniziale del repository

Al momento della stesura, il lavoro di canary M1 è presente nel branch `feature/m1-kernel-canary`, che contiene nove commit in più rispetto a `main`. Il canary produce una pipeline ELF secondo la documentazione del branch, ma non è ancora un'immagine avviabile tramite Limine. Non è stato eseguito un build in questa sessione: nessun test è dichiarato superato.

## Regola di avanzamento

Ogni requisito passa a completato solo con una prova ripetibile. Un documento scritto, un report di agente o un commit non costituiscono da soli prova di build, boot o test.

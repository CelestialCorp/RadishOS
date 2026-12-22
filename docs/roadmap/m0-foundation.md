# M0 — Fondazioni

**Stato:** in lavorazione. Questo documento definisce deliverable e criteri verificabili; non dichiara M0 completata.

## Obiettivo
Stabilire i contratti architetturali e di sviluppo necessari per iniziare M1
senza trasformare proposte o accordi tra agenti in decisioni approvate.

## Decisioni approvate dal fondatore
1. **Toolchain:** LLVM/Clang + LLD; versioni esatte da fissare.
2. **Driver:** scelta kernel-space/user-space rinviata a valutazione dedicata.
3. **IOMMU:** non blocca M0–M4; requisiti di sicurezza da definire per M5.
4. **POSIX:** profilo v0 guidato dalle applicazioni; non conformità generale.
5. **Test:** T1–T5 baseline strategia M0/M1; gate coerenti con dipendenze.
6. **GitHub review:** tre esiti e protezione di `main` prima dello sviluppo condiviso.

Le raccomandazioni degli agenti non sono approvazioni.

## Deliverable M0
- Obiettivi, non-obiettivi e principi architetturali.
- Confini kernel/user space.
- Processo di boot e scelte aperte.
- Requisiti CPU x86-64 e modello iniziale indirizzi.
- Ownership IRQ/MMIO/DMA.
- Strategia T1–T5 con criteri binari.
- Registro ADR.
- Policy contributi, sicurezza, terze parti e stile.
- Allineamento documentazione/repository.
- Toolchain candidata, controlli versione, T1/T2 automatizzati e raccolta prove.

## Fuori da M0
Boot reale Limine e seriale (M1); IDT/eccezioni (M2); PMM/VMM (M3);
processi/scheduler (M4); user mode/syscall/IPC/capability/IOMMU (M5);
servizi/VFS/device manager (M6).

## Criteri di uscita proposti
- [ ] Documenti M0 previsti esistenti e verificabili oppure esplicitamente rinviati.
- [ ] ADR effettivi completi; temi pianificati distinti dagli ADR esistenti.
- [ ] Sei decisioni del fondatore riportate senza ampliamenti.
- [ ] Versioni toolchain approvate e metodo ripetibile di installazione/verifica.
- [ ] Contratto Limine con base revision, commit, richieste, layout e memoria.
- [ ] Proposta T1/T2 gate M0 approvata; entrambi passano con log/hash.
- [ ] T3–T5 allocati secondo dipendenze.
- [ ] Matrice IRQ/MMIO/DMA senza affermazioni di isolamento DMA non dimostrate.
- [ ] Review documentata e protezione `main` verificata.
- [ ] Documentazione fedele allo stato reale del repository.

## Stato toolchain e CI — Blocco 3
- LLVM/Clang/LLD 23.1.8 è una candidata Proposed in `toolchain/versions.mk`, non un pin approvato.
- `tools/check-toolchain.sh` rifiuta versioni Clang/LLD diverse.
- `tools/test-reproducible-build.sh` automatizza due build pulite e confronto hash.
- `tools/test-verify-negative.sh` prova che l'entry point ELF errato venga rifiutato.
- `.github/workflows/build.yml` esegue T1/T2 e archivia log e artefatti.
- CI non è ancora uno status check obbligatorio; ruleset `main` non modificata.
- Runner Ubuntu e pacchetti host non sono ancora fissati con snapshot immutabile.
- Il workflow deve completare un'esecuzione verde prima di validare la candidata.

## Regola
Ogni requisito passa a completato solo con prova ripetibile. Un file o un
commit non dimostra da solo build, boot o test.


## Audit di chiusura M0 — 22 dicembre 2026

Questa sezione registra lo stato osservato, non dichiara la milestone completata.

| Deliverable | Stato verificato | Evidenza / limite |
| --- | --- | --- |
| Obiettivi, principi, architettura e confini kernel/user-space | Presente, contenuto iniziale | ADR 0001/0003 e specifiche; scelte di stile kernel restano Open/Proposed. |
| Piattaforma e requisiti CPU x86-64 | Specifica presente; baseline hardware aperta | ADR 0002 e cpu-requirements.md; il modello CPU minimo è un gate di compatibilità M1. |
| Contratto boot e layout memoria | Documentati come proposte | Specifica Limine collegata a commit immutabile; base revision 6 e layout higher-half non approvati. |
| Ownership IRQ/MMIO/DMA | Presente | Matrice di fase; non dichiara isolamento DMA senza IOMMU. |
| Strategia T1–T5 | Presente e corretta | T1–T5 baseline approvata; T5 assegnato a M2. T1/T2 come gate M0 restano proposta. |
| Registro ADR | File iniziali creati e indicizzati | ADR 0001–0008, 0010–0011, 0013–0016; 0009 e 0012 sono futuri. |
| Policy contributi, sicurezza, terze parti, condotta e agenti | Presente | CONTRIBUTING, SECURITY, THIRD_PARTY, CODE_OF_CONDUCT, AGENTS. |
| Toolchain | Candidata fissata e testata | LLVM/Clang/LLD 23.1.8 e pacchetti apt esatti sono Proposed, non pin ufficiale approvato. |
| Licenza | **Bloccante / Open** | LICENSE richiesto dalla struttura M0; ADR 0016 attende scelta esplicita del fondatore. |
| CI e prove | Parziali | T1 PASS nel run 510195; T2 non raggiunto in quel run. verify-boot falliva per falso positivo del controllo x87; correzione in commit 5c4c2ca, verificata localmente sugli ELF archiviati e con fixture negative Clang/LLD 17. CI non rieseguita sul commit corretto. |
| Revisione indipendente finale | In attesa | Report Gemini/Perplexity precedenti alle ultime correzioni; nuova review non ancora ottenuta. |

### Regressione verifier trovata e corretta

Nei run CI 51019531674 (push) e 51019539499 (PR), T1 e compilazione dei kernel sono riusciti, ma verify-boot è fallito. L'analisi dell'artefatto ha isolato il difetto: la regex che riconosceva il registro x87 st intercettava anche la sottostringa st nel mnemonico ordinario test. La regex è stata corretta in commit 5c4c2ca5c1e9125c7302074e0d4468ff59091e37. La versione corretta ha verificato localmente gli ELF kernel-test.elf e kernel-negative.elf; fixture negative con istruzione SIMD e con PT_INTERP sono state entrambe rifiutate. Questa verifica locale ha usato Clang/LLD 17.0.0 e non sostituisce una CI con la candidata 23.1.8.

### Decisioni necessarie per chiudere M0

- Il fondatore deve scegliere la licenza e autorizzare il relativo file LICENSE.
- Il fondatore deve approvare o rifiutare la candidata LLVM/Clang/LLD 23.1.8 come pin ufficiale.
- Va confermato se T1/T2 sono gate formali di uscita M0, oltre a essere parte della baseline T1–T5.
- La review finale indipendente deve coprire i documenti aggiornati e le ultime correzioni.

Fino alla risoluzione di questi punti e alla raccolta delle prove mancanti, lo stato rimane **M0 IN LAVORAZIONE**.

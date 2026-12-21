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

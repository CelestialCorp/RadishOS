# M0 — Fondazioni

**Stato:** COMPLETATA. T1/T2 e l'intero workflow sono PASS sul commit 2547abb42ff6c82c2ab382dac031478956bf659e; entrambi i trigger push e pull_request sono SUCCESS.

## Obiettivo

Stabilire i contratti architetturali, le decisioni, le policy e la toolchain necessari per iniziare M1 senza trasformare raccomandazioni o dettagli implementativi in decisioni non tracciate.

## Decisioni approvate e registrate

1. **Piattaforma:** x86-64 come piattaforma iniziale; minimo modello CPU/feature bitmap da fissare e testare in M1.
2. **Boot:** Limine v12.12.0, protocol base revision 6 e riferimento normativo immutabile 877c2d4c50e170575f8b8e7fbf7b8fa89b1dc157 per il primo percorso M1 (ADR 0007).
3. **Layout:** ELF64 non rilocabile higher-half, base virtuale 0xffffffff80000000 per il primo kernel (ADR 0008).
4. **Toolchain:** LLVM/Clang/LLD 23.1.8 come pin iniziale; pacchetti esatti in toolchain/versions.mk (ADR 0013).
5. **Driver:** scelta generale kernel-space/user-space rinviata a valutazione dedicata prima di M5 (ADR 0006).
6. **IOMMU:** non blocca M0–M4; requisiti DMA/IOMMU da definire per M5.
7. **POSIX:** profilo v0 guidato dalle applicazioni, senza promessa di conformità generale (ADR 0014).
8. **Test:** T1/T2 gate M0, T3/T4 gate M1, T5 gate M2 (ADR 0010).
9. **Review:** tre esiti e protezione main tramite PR, con limiti della configurazione GitHub documentati (ADR 0015).
10. **Licenza:** BSD-2-Clause, copyright 2026 CelestialCorp (ADR 0016).

## Deliverable M0

- [x] Obiettivi e non-obiettivi iniziali, con ADR 0001.
- [x] Principi architetturali e confini kernel/user-space.
- [x] Contratto boot iniziale, revisione protocollo, richieste e sequenza.
- [x] Piattaforma x86-64 e limiti della dichiarazione di compatibilità CPU.
- [x] Layout iniziale degli indirizzi virtuali.
- [x] Ownership IRQ/MMIO/DMA e limiti IOMMU.
- [x] Strategia T1–T5 e allocazione dei gate.
- [x] Registro ADR con stati Accepted/Proposed/Deferred/Open e temi futuri distinti.
- [x] Policy contribuzione, sicurezza, terze parti, condotta, agenti e stile.
- [x] Licenza root BSD-2-Clause e intestazione copyright.
- [x] Roadmap generale e documentazione indicizzata.
- [x] Toolchain versionata e controlli automatici.
- [x] Protezione main e processo PR verificati e documentati.

## Criteri di uscita

- [x] Documenti M0 previsti presenti, o rinvii motivati esplicitamente.
- [x] Decisioni M0 necessarie per M1 registrate in ADR.
- [x] Temi che non bloccano M1 rinviati con milestone e trigger espliciti.
- [x] Toolchain iniziale fissata a LLVM/Clang/LLD 23.1.8 e pacchetti esatti registrati.
- [x] Contratto Limine e layout iniziale approvati e riferiti a commit immutabile.
- [x] T1/T2 formalizzati come gate M0.
- [x] T1 e T2 PASS sul commit 2547abb42ff6c82c2ab382dac031478956bf659e; log, versioni e SHA-256 allegati.
- [x] T3–T5 allocati alle milestone dipendenti; T5 resta M2.
- [x] Matrice IRQ/MMIO/DMA non dichiara isolamento DMA non dimostrato.
- [x] Review interna documentata e protezione main verificata.
- [x] CI finale verificata sul commit di chiusura 2547abb42ff6c82c2ab382dac031478956bf659e; push e PR SUCCESS.

## Limiti espliciti e rinvii

- Il minimo modello CPU, le feature CPUID, NX e il QEMU CPU model normativo sono gate M1, prima di dichiarare compatibilità hardware.
- UEFI boot non è ancora verificato; M1 deve testarlo prima di dichiarare supporto BIOS/UEFI completo.
- GDT/IDT, eccezioni e interrupt appartengono a M2.
- PMM/VMM appartengono a M3.
- Stile kernel, IPC e capability sono rinviati alla progettazione user-space/sicurezza prima di M5 (ADR 0003–0005).
- La collocazione generale dei driver resta Deferred prima di M5 (ADR 0006).
- Snapshot immutabile del runner GitHub-hosted e dei repository apt non è disponibile; CI registra le versioni installate. Non si dichiara riproducibilità tra runner arbitrariamente diversi.
- CI non è ancora uno status check obbligatorio per main; la ruleset attuale è documentata in ADR 0015.

## Evidenze precedenti e correnti

### T1/T2 storici

- T1/T2 erano passati in precedenti ambienti Clang/LLD 17.0.0 e 17.0.6; queste prove non sostituiscono il pin ufficiale 23.1.8.
- Il workflow T1/T2 ha verificato la candidata 23.1.8 sul commit bf58f2ff164402d899439a01d644a431a0e8e8b0.
- La chiusura M0 richiede una nuova run sul commit finale, perché modifiche successive hanno toccato il verifier.

### Regressione verifier

Nei run 51019531674 (push) e 51019539499 (PR), il verifier aveva un falso positivo: la regex del registro x87 st intercettava la sottostringa st del mnemonico test. La correzione è stata introdotta nel commit 5c4c2ca5c1e9125c7302074e0d4468ff59091e37. In seguito il controllo è stato esteso a tutti i mnemonici che iniziano con f e alle fixture negative SIMD, x87 e PT_INTERP. La verifica locale precedente era su Clang/LLD 17; la CI finale con 23.1.8 è obbligatoria.

### Verifica CI M0/M1 — 22 dicembre 2026

Commit verificato: `2547abb42ff6c82c2ab382dac031478956bf659e`.

- Push run [51023053912](https://github.com/CelestialCorp/RadishOS/actions/runs/51023053912): SUCCESS.
- PR run [51023061813](https://github.com/CelestialCorp/RadishOS/actions/runs/51023061813): SUCCESS.
- Toolchain LLVM/Clang/LLD 23.1.8: PASS.
- T1 e controllo negativo T1: PASS.
- T2: PASS; SHA-256 identico `8b189dadb07187b64e0e6b727fc9b642ff7bb9cb60ca36a0867e0ff1d1bea4b0` per entrambe le build.
- Verifica ELF PASS per kernel-boot, kernel-test e kernel-negative.
- Fixture negative SIMD, x87 e PT_INTERP tutte rifiutate.
- Test host libk string/memory/format: PASS.
- QEMU positivo: PASS (exit 33, marker RADISHOS:BOOT:PASS); negativo: PASS (exit 35, marker RADISHOS:BOOT:FAIL:INJECTED).
- Artifact `radishos-m1-boot-evidence`, ID `17532031332`, SHA-256 `05c324df81c5a293cfbb93f26b237c171f763a32153f5c92d71d051b5b16b9da`.

Queste prove chiudono i gate M0 e forniscono la verifica corrente dei test M1 eseguiti dal workflow.

### M1 storico

T3/T4 BIOS/QEMU erano PASS sul commit 862f0158539b2e3c3fb78fe35f386e124cd7da02, con push run 50770662427, PR run 50770669616 e artifact 17424396657. Questi risultati sono storici e non certificano il commit finale M0/M1.

## Regola di chiusura

M0 è **COMPLETATA** sul commit verificato sopra: i gate T1/T2 sono PASS, il workflow push/PR è SUCCESS, i log e gli hash sono disponibili e la tree audit ha confermato tutti i file M0 previsti. I limiti M1/M2/M5 elencati in questo documento non sono blocchi M0. Il branch di lavoro resta feature/m1-kernel-canary; non effettuare merge su main senza autorizzazione separata.
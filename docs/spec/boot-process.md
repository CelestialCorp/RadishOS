# Processo di boot — contratto iniziale

**Stato:** contratto approvato per il primo percorso di boot M1. Le estensioni oltre questo percorso restano fuori ambito.

## Obiettivo e perimetro

Descrivere il contratto tra il bootloader Limine e il kernel x86-64. M0 definisce il contratto; M1 lo implementa e dimostra con un avvio reale in QEMU.

Il repository mantiene due target distinti: `kernel.elf` è il canary T1/T2 con linker script low-memory e non è un'immagine Limine; `kernel-boot.elf` è il kernel M1 higher-half con richieste Limine, entry assembly, diagnostica seriale e ISO BIOS/UEFI. Le verifiche del canary non sostituiscono le verifiche di boot M1.

## Riferimento Limine

**Decisione:** usare la base revision 6 del Limine Boot Protocol, con riferimento immutabile `877c2d4c50e170575f8b8e7fbf7b8fa89b1dc157` e bootloader Limine v12.12.0.

Prima di implementare il boot, il repository deve registrare:
- URL canonico della specifica;
- commit esatto del repository `limine-protocol` usato come riferimento;
- data di consultazione;
- versione/commit del bootloader Limine utilizzato nei test;
- hash degli artefatti di bootloader eventualmente vendorizzati.

La revisione di base non deve essere dedotta dalla versione del bootloader. Il riferimento normativo è fissato al commit immutabile `877c2d4c50e170575f8b8e7fbf7b8fa89b1dc157` del repository limine-protocol. Il bootloader di test è Limine v12.12.0; l'archivio sorgente è verificato tramite SHA-256 registrato in `toolchain/versions.mk`. Base revision 6 e versione del bootloader sono decisioni Accepted negli ADR 0007 e 0008.

## Richieste del protocollo

L'implementazione deve usare il meccanismo corrente dei delimitatori di inizio e fine delle richieste, con gli allineamenti richiesti dalla specifica di riferimento.

Non usare la sezione `.limine_reqs`: è deprecata e rimossa a partire dalla base revision 1.

Ogni richiesta deve:
- essere dichiarata secondo la struttura prevista dalla revisione fissata;
- restare in una sezione mantenuta dal linker;
- essere allineata come richiesto;
- avere una risposta verificata prima che il kernel la utilizzi.

## Formato e layout dell'immagine

ELF64 x86-64 è una scelta di progetto prevista dal canary, non un requisito universale imposto dal protocollo Limine.

**Decisione architetturale:** kernel non rilocabile collegato direttamente nella higher half, con indirizzi virtuali del kernel a partire da `0xffffffff80000000` (ADR 0008). Il bootloader deve caricare l'immagine secondo il contratto di indirizzamento della specifica Limine fissata. Non si introduce un relocation slide del kernel nella prima implementazione.

Questa proposta separa nettamente il canary attuale (link a indirizzo basso) dall'immagine di boot M1. Il linker script corrente non deve essere riutilizzato per l'immagine Limine senza una revisione completa.

Il linker script per il boot deve:
- separare segmenti e permessi di codice, dati read-only e dati scrivibili;
- evitare segmenti RWX;
- mantenere le sezioni delle richieste Limine;
- definire esplicitamente gli indirizzi virtuali e i load address compatibili con il protocollo;
- essere verificato sui program header dell'ELF prodotto.

I permessi ELF RX/R/RW devono essere corretti e verificati. La disponibilità hardware di NX resta facoltativa per M1 secondo la proposta CPU ADR 0017; RadishOS non dichiara W^X hardware quando NX non è disponibile.

## Stato iniziale della CPU e passaggio di controllo

L'entry assembly deve dipendere esclusivamente dalle garanzie dichiarate dalla revisione Limine fissata. Non deve presumere che IDT, TSS o altri stati non garantiti siano già inizializzati.

Il contratto di handoff deve esplicitare almeno:
- **Stack:** usare lo stack iniziale fornito dal bootloader secondo la specifica e, se necessario, richiederne la dimensione tramite la feature prevista. Non assumere uno stack arbitrario né sovrascriverlo prima di aver predisposto uno stack di proprietà del kernel.
- **GDT:** non conservare riferimenti a una GDT collocata in memoria reclaimable del bootloader. Installare una GDT di proprietà del kernel prima di consentire il riuso di tale memoria.
- **IDT:** trattare lo stato dell'IDT come non garantito; installare una IDT valida nella milestone M2 prima di abilitare interrupt o dipendere da gestori di eccezione.
- **Risposte Limine:** identificare quali strutture e buffer risiedono in memoria reclaimable. Copiare o consumare tutte le informazioni necessarie prima di restituire tali regioni all'allocatore fisico.
- **ABI:** mantenere lo stack allineato secondo l'ABI x86-64 prima di chiamare codice C.

Il kernel deve stabilire il proprio ambiente di esecuzione prima di chiamare codice C:
- stack valido e allineato secondo ABI;
- direzione di esecuzione e simbolo di ingresso definiti dal linker;
- disciplina esplicita per interrupt e stato CPU;
- nessun uso di floating point/SIMD nella fase di handoff, salvo inizializzazione esplicita e contratto ABI verificato.

## Paginazione e memoria

**Decisione per M1:** richiedere esattamente paging x86-64 a quattro livelli e verificare la risposta del bootloader prima di usare le tabelle.

Il kernel non deve assumere:
- un offset HHDM costante;
- che ogni indirizzo fisico sia accessibile attraverso l'HHDM;
- che tutti i tipi di memoria siano equivalenti;
- che il framebuffer sia sempre disponibile.

La mappa di memoria deve essere interpretata secondo i tipi definiti dalla revisione di protocollo adottata. Le regioni marcate reclaimable dal bootloader possono essere riutilizzate solo dopo che il kernel ha smesso di dipendere da ogni oggetto collocato al loro interno.

## Inventario delle risposte e delle strutture di boot

Il contratto deve elencare le feature richieste e distinguere le risposte opzionali da quelle non richieste. La build M1 corrente richiede base revision, bootloader information, HHDM, paging mode e memory map; il framebuffer è opzionale. Non sono attualmente richieste le feature Module, RSDP, SMBIOS, EFI System Table, EFI memory map, TPM event log o multiprocessor. Il kernel non deve presumere che i relativi puntatori o dati siano disponibili. Se una milestone futura ne avrà bisogno, dovrà aggiungere la richiesta esplicita, validare la risposta e documentare il ciclo di vita.

Con base revision 4 o superiore, il protocollo garantisce il mapping HHDM delle regioni ACPI reclaimable, ACPI NVS e reserved-mapped e delle tabelle ACPI indicate dalla specifica. Questa garanzia non significa che RadishOS abbia già richiesto o interpretato RSDP/ACPI. La gestione ACPI resta fuori da M1 e va implementata nella milestone assegnata.

Per x86-64, la specifica definisce lo stato di ingresso: GDT in memoria bootloader-reclaimable, IDT indefinita, IF/DF/VM cleared, CR0/CR4/EFER con i bit indicati dalla revisione, stack iniziale di almeno 64 KiB (o la dimensione richiesta tramite Stack Size), registri generali azzerati. Da base revision 5, il task register non indica una TSS e IDTR ha base/limite zero; i bit CR0/CR4/EFER non esplicitamente previsti sono azzerati. Questi dettagli sono parte del contratto da rispettare, non stati che il kernel può presumere differenti.

Fonte normativa di lavoro: [Limine Boot Protocol, commit immutabile 877c2d4c50e170575f8b8e7fbf7b8fa89b1dc157](https://github.com/Limine-Bootloader/limine-protocol/blob/877c2d4c50e170575f8b8e7fbf7b8fa89b1dc157/PROTOCOL.md). La base revision 6 è la revisione approvata per il primo percorso di boot M1 (ADR 0007).

## Diagnostica

L'output seriale è responsabilità del kernel e richiede un driver UART in M1. Non è una funzionalità fornita dal protocollo Limine.

Il framebuffer è opzionale: se non viene restituita una risposta valida, il kernel deve continuare senza framebuffer e usare il percorso seriale per la diagnostica.

Il percorso di log minimo deve poter segnalare:
- ingresso nel kernel;
- versione/revisione del contratto di boot;
- disponibilità delle risposte richieste;
- eventuali errori di validazione;
- esito del test di avvio.

## Sequenza di avvio prevista per M1

1. Limine carica l'immagine kernel e prepara le risposte richieste.
2. L'entry assembly riceve il controllo usando lo stack e lo stato CPU garantiti dal protocollo.
3. L'entry M1 stabilisce lo stack proprio, mantenendo gli interrupt disabilitati.
4. Il kernel inizializza la seriale e valida le risposte Limine per bootloader, HHDM, paging mode e memory map.
5. Nome/versione bootloader e tutte le entry della memory map vengono copiate in buffer statici kernel; nessun puntatore alle risposte viene conservato nell'interfaccia normalizzata.
6. Il kernel non libera memoria bootloader-reclaimable e non cambia la GDT iniziale in M1; ciò evita di riutilizzare pagine mentre la GDT può ancora risiedervi. La GDT propria e il relativo handoff diventano prerequisiti espliciti prima di qualunque reclaim futuro.
7. Il kernel registra i metadati validati e resta in uno stato controllato.

Questa sequenza descrive il percorso M1 consolidato. L'installazione della GDT propria e di una IDT completa, insieme alle eccezioni, resta assegnata a M2; fino ad allora M1 non libera memoria reclaimable e non abilita interrupt.

## Criteri di verifica

- [x] Commit immutabile della specifica e revisione Limine fissati in ADR 0007 e `toolchain/versions.mk`.
- [x] Layout non rilocabile higher-half approvato in ADR 0008; linker script M1 dedicato.
- [x] Delimitatori di richiesta presenti e mantenuti nel binario; nessuna sezione `.limine_reqs`.
- [x] Program header senza segmenti RWX.
- [x] Stack kernel di proprietà predisposto e allineato prima della chiamata C; memoria reclaimable non viene riutilizzata.
- [ ] **Prerequisito prima di qualsiasi reclaim futuro:** GDT di proprietà del kernel installata e verificata (rinviato a M2).
- [x] Metadati bootloader e memory map copiati in buffer kernel statici; nessun reclaim è eseguito in M1.
- [x] Modalità paging x86-64 a quattro livelli richiesta e risposta verificata.
- [x] Memory map copiata e tipizzata; offset HHDM acquisito senza assunzioni su un valore costante.
- [x] Framebuffer opzionale e seriale implementata dal kernel.
- [x] Avvio QEMU ripetibile BIOS e UEFI con log seriale e risultato macchina leggibile.

## Questioni aperte

- Approvazione della baseline CPU x86-64-v1, del modello QEMU `qemu64` e della policy NX per M1, proposta in ADR 0017.
- GDT/TSS/IDT, interrupt e reclaim restano fuori ambito e sono prerequisiti di M2.

Le decisioni approvate per il primo percorso M1 sono registrate negli ADR 0007 e 0008. Il contratto minimo CPU resta una proposta separata in ADR 0017, in attesa di approvazione.


## Stato dell'implementazione M1 — Blocchi 4 e 5

Il branch contiene ora un percorso di boot separato dal canary T1/T2:

- kernel M1 in kernel/kernel.c;
- entry assembly che disabilita gli interrupt, pulisce DF, passa a uno stack BSS di proprietà del kernel da 64 KiB e allinea RSP prima della chiamata C;
- tag base revision 6 e delimitatori di richiesta Limine nella sezione mantenuta .limine_requests;
- linker script dedicato con VMA higher-half, segmenti RX/R/RW distinti e nessun segmento RWX intenzionale;
- UART COM1 in polling per la diagnostica;
- configurazione Limine e script per creare un'immagine ISO ibrida BIOS/UEFI;
- harness QEMU per T3 positivo e T4 negativo controllato.

Il kernel M1 non installa ancora una GDT propria e non restituisce memoria reclaimable. Usa le risposte Limine necessarie, ne valida i contenuti e copia i metadati richiesti in strutture statiche kernel senza conservarne i puntatori. La GDT iniziale resta intatta e il kernel non tenta di riutilizzare memoria del bootloader. L'IDT resta non definita e gli interrupt restano disabilitati: eccezioni, IDT e interrupt appartengono a M2.

T4 usa una build con errore intenzionalmente iniettato per dimostrare che l'harness riconosce un esito negativo. Non è un test che dimostri il rifiuto da parte di Limine di ogni immagine malformata.

**Stato delle prove:** T3/T4 BIOS e T3 UEFI sono PASS sul commit `3ee032cc3c91d5ab05bbc20a5245db45d3461d3b` nelle run push `51031023831` e pull_request `51031038875`; log e artefatti sono conservati nell'artefatto CI ID `17535572541`.


## Evidenza di primo boot — 21 dicembre 2026

Il percorso BIOS di M1 è stato avviato con Limine v12.12.0 in QEMU. Il test positivo ha prodotto il marker seriale RADISHOS:BOOT:PASS e l'exit status host 33. Il test negativo con errore iniettato ha prodotto RADISHOS:BOOT:FAIL:INJECTED e l'exit status host 35.

Run CI push 50770662427 e pull_request 50770669616: entrambe SUCCESS sul commit 862f0158539b2e3c3fb78fe35f386e124cd7da02. L'artifact radishos-m1-boot-evidence, ID 17424396657, contiene ELF, ISO e log.

Il test dimostra l'avvio BIOS/QEMU e il controllo del percorso seriale; non dimostra ancora il boot UEFI. Base revision 6 e layout higher-half sono decisioni accettate per il primo percorso M1.


## Blocco 5 — normalizzazione delle informazioni di boot

Il codice M1 ora richiede e valida bootloader info (opzionale), HHDM, paging mode
x86-64 a quattro livelli e memory map. Le entry della memory map vengono
validate (puntatori, lunghezze, overflow, capacità massima) e copiate in un
array statico kernel. I dati stringa del bootloader vengono copiati in buffer
kernel. Nessun puntatore alle risposte Limine viene conservato dall'interfaccia
normalizzata. Non viene liberata memoria bootloader-reclaimable.

Il framebuffer è richiesto come funzionalità opzionale: il kernel ne verifica
i metadati e li registra se disponibili; la seriale resta il canale primario.
Non è ancora presente un renderer.

La GDT iniziale non viene sostituita in M1 e non si abilita l'IDT/interrupt.
Prima di qualsiasi futuro reclaim, M2 dovrà installare e verificare una GDT
kernel-owned e predisporre l'IDT secondo il contratto CPU.

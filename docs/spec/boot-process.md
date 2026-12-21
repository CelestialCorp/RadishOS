# Processo di boot — contratto iniziale

**Stato:** proposta tecnica per M1; non è un'approvazione del fondatore. Le scelte non confermate sono indicate come tali.

## Obiettivo e perimetro

Descrivere il contratto tra il bootloader Limine e il kernel x86-64. M0 definisce il contratto; M1 lo implementa e dimostra con un avvio reale in QEMU.

Il canary attualmente presente nel branch `feature/m1-kernel-canary` non implementa questo contratto: il suo linker script colloca il codice a `0x00100000`, l'entry point non contiene richieste Limine e il kernel non produce output diagnostico. È un artefatto di verifica della pipeline compiler/linker, non un'immagine da avviare con Limine.

## Riferimento Limine

**Proposta da sottoporre al fondatore:** usare la base revision 6 del Limine Boot Protocol.

Prima di implementare il boot, il repository deve registrare:
- URL canonico della specifica;
- commit esatto del repository `limine-protocol` usato come riferimento;
- data di consultazione;
- versione/commit del bootloader Limine utilizzato nei test;
- hash degli artefatti di bootloader eventualmente vendorizzati.

La revisione di base non deve essere dedotta dalla versione del bootloader. La specifica deve essere fissata a un commit immutabile.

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

La proposta architetturale da validare è un kernel non rilocabile collocato nella higher half, a partire da un indirizzo virtuale non inferiore a `0xffffffff80000000`. Il linker script corrente a indirizzo fisico/virtuale basso non soddisfa ancora questo contratto e non va riutilizzato come linker script di boot senza una revisione.

Il linker script per il boot deve:
- separare segmenti e permessi di codice, dati read-only e dati scrivibili;
- evitare segmenti RWX;
- mantenere le sezioni delle richieste Limine;
- definire esplicitamente gli indirizzi virtuali e i load address;
- essere verificato sui program header dell'ELF prodotto.

Il supporto NX e i permessi dei segmenti devono essere trattati come requisiti del contratto, non come assunzioni implicite.

## Stato iniziale della CPU

La entry assembly deve dipendere esclusivamente dalle garanzie dichiarate dalla revisione Limine fissata. Non deve presumere che IDT, TSS o altri stati non garantiti siano già inizializzati.

Il kernel deve stabilire il proprio ambiente di esecuzione prima di chiamare codice C:
- stack iniziale valido e allineato secondo ABI;
- direzione di esecuzione e simbolo di ingresso definiti dal linker;
- disciplina esplicita per interrupt e stato CPU;
- nessun uso di floating point/SIMD nella fase di handoff, salvo inizializzazione esplicita e contratto ABI verificato.

La dimensione dello stack iniziale deve essere una richiesta/parametro esplicito, non un valore casuale o implicito.

## Paginazione e memoria

**Proposta da validare:** richiedere esattamente paging x86-64 a quattro livelli e verificare la risposta del bootloader prima di usare le tabelle.

Il kernel non deve assumere:
- un offset HHDM costante;
- che ogni indirizzo fisico sia accessibile attraverso l'HHDM;
- che tutti i tipi di memoria siano equivalenti;
- che il framebuffer sia sempre disponibile.

La mappa di memoria deve essere interpretata secondo i tipi definiti dalla revisione di protocollo adottata. Ogni regione deve conservare il proprio tipo e le proprie restrizioni.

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
2. L'entry assembly riceve il controllo e stabilisce lo stack previsto.
3. Il kernel valida le risposte Limine prima di dereferenziarle.
4. Il kernel inizializza il percorso seriale di diagnostica.
5. Il kernel registra le informazioni essenziali di boot e la mappa di memoria.
6. Il kernel segnala il completamento dell'inizializzazione minima e resta in uno stato controllato.

Questa sequenza è un obiettivo di implementazione M1, non una descrizione del canary attuale.

## Criteri di verifica

- [ ] Commit della specifica e revisione Limine fissati.
- [ ] ELF e linker script coerenti con il layout higher-half approvato.
- [ ] Delimitatori di richiesta presenti e mantenuti nel binario; nessuna sezione `.limine_reqs`.
- [ ] Program header senza segmenti RWX.
- [ ] Stack iniziale esplicito e validato.
- [ ] Modalità di paging richiesta e risposta verificata.
- [ ] Mappa di memoria e HHDM trattati secondo il protocollo.
- [ ] Framebuffer opzionale e seriale implementata dal kernel.
- [ ] Avvio QEMU ripetibile con log seriale e risultato macchina leggibile.

## Questioni aperte

- Approvazione della base revision 6 e del commit esatto della specifica.
- Approvazione del layout higher-half e dei dettagli del linker script.
- Dimensione dello stack iniziale.
- Configurazione QEMU e versione Limine da fissare.
- Eventuali richieste Limine aggiuntive strettamente necessarie a M1.

Nessuna di queste proposte diventa decisione architetturale finché non viene approvata e registrata in un ADR.

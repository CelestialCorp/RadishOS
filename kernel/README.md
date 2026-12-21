# Kernel RadishOS

Il kernel M1 è un eseguibile freestanding x86-64 avviato tramite Limine.

## Responsabilità implementate in M1

- ingresso assembly e stack iniziale di proprietà del kernel;
- richieste Limine e normalizzazione delle informazioni di boot;
- copia limitata della memory map in memoria statica kernel;
- diagnostica seriale COM1 in polling, logging e formattazione numerica;
- rilevamento opzionale del framebuffer (nessun renderer ancora);
- gestione panic e primitive libk;
- nessuna abilitazione degli interrupt e nessun riuso di memoria reclaimable.

GDT/IDT, eccezioni, timer e interrupt controller appartengono a M2. PMM/VMM e
gestione paging dinamica appartengono a M3. Nessun componente futuro deve essere
simulato da stub che dichiarano funzionalità non implementate.

# Kernel RadishOS

Il kernel è un eseguibile freestanding x86-64 avviato tramite Limine.

## Responsabilità implementate

### M1 — Boot
- ingresso assembly e stack iniziale di proprietà del kernel;
- richieste Limine e normalizzazione delle informazioni di boot;
- copia limitata della memory map in memoria statica kernel;
- diagnostica seriale COM1 in polling, logging e formattazione numerica;
- rilevamento opzionale del framebuffer (nessun renderer);
- gestione panic e primitive libk.

### M2 — CPU e interrupt
- rilevamento CPUID e report delle feature CPU;
- GDT, TSS a 64 bit, RSP0 e stack IST;
- IDT a 256 entry, stub Assembly e frame normalizzato;
- dispatcher eccezioni, test breakpoint e invalid opcode controllato;
- PIC legacy rimappato e mascherato;
- Local APIC xAPIC con mapping UC ristretto, timer calibrato tramite PIT ed EOI;
- test QEMU BIOS/UEFI e debug GDB.

## Confini

M2 abilita IF soltanto dopo aver inizializzato e verificato le strutture e il timer. Il mapping APIC è l'unica modifica page-table ammessa in M2; PMM, VMM generale, paging dinamico e TLB manager appartengono a M3. IOAPIC, SMP, scheduler, FPU/SSE ownership, ring 3 e syscall appartengono a milestone successive.

# Test RadishOS

## M1

- T1: verifica ELF freestanding positiva e controllo negativo dell'entry point.
- T2: riproducibilità tra due build pulite.
- T3: boot BIOS in QEMU con marker seriale positivo.
- T4: errore kernel intenzionalmente iniettato e riconosciuto dall'harness.
- Test host libk: stringhe, memoria e conversione intera in base 10/16, eseguiti senza collegare la libc al kernel.

Comandi: `make test`, `make test-libk` e `make qemu-test`.

T5 e i test di eccezioni appartengono a M2 dopo l'installazione di IDT e handler.

## M6 — PROCESS_SPAWN / PROCESS_WAIT

`make qemu-test` verifica queste syscall attraversando programmi Ring 3
caricati dall'initrd di test. Il test copre immagini valide, inesistenti e
non ELF; campi riservati e puntatori non validi; capability PROCESS_MANAGER
assente o senza `SPAWN`; tipo capability errato; PID distinti; attesa
non-blocking e raccolta normale/per fault; risultato, doppia raccolta e
attesa non autorizzata. Un'immagine ELF invalida verifica anche il rifiuto
e il cleanup del processo non avviato. Il test non simula l'uscita: i
processi figli eseguono realmente e il kernel ne raccoglie il risultato.

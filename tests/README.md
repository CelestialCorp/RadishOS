# Test RadishOS

## M1

- T1: verifica ELF freestanding positiva e controllo negativo dell'entry point.
- T2: riproducibilità tra due build pulite.
- T3: boot BIOS in QEMU con marker seriale positivo.
- T4: errore kernel intenzionalmente iniettato e riconosciuto dall'harness.
- Test host libk: stringhe, memoria e conversione intera in base 10/16, eseguiti senza collegare la libc al kernel.

Comandi: `make test`, `make test-libk` e `make qemu-test`.

T5 e i test di eccezioni appartengono a M2 dopo l'installazione di IDT e handler.

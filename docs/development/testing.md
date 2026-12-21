# Test M1

## Verifiche automatizzate

```sh
make verify
make verify-negative
make boot-kernel verify-boot
make test-libk
make qemu-test
```

- T1 controlla il canary freestanding e il suo entry point.
- T2 confronta due build pulite del canary.
- T3 avvia l'immagine M1 in QEMU e controlla il marker seriale.
- T4 verifica che l'harness riconosca l'errore intenzionale del kernel test.
- `test-libk` compila ed esegue test host isolati delle primitive stringa, memoria e formattazione intera.

T5 non è implementato in M1: dipende da IDT/eccezioni in M2.

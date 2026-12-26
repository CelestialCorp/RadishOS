# Test interni kernel

I test che richiedono privilegi CPU, dispositivi o stato kernel vengono
eseguiti nel kernel QEMU.

Il supporto M1 è separato in:
- `test.c`: esiti PASS/FAIL del kernel test;
- `test_serial.c`: marker seriali deterministici;
- `test_exit.c`: uscita controllata tramite QEMU `isa-debug-exit`;
- `test.h`: interfaccia comune.

I file vengono collegati soltanto nelle immagini kernel positive/negative
usate da T3/T4; il kernel di avvio standard non include il test harness.
T5, eccezioni e IDT sono rinviati a M2.

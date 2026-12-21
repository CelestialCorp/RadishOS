# Test interni kernel

I test che richiedono privilegi CPU, dispositivi o stato kernel vengono
eseguiti nel kernel QEMU. In M1 il runner T3/T4 verifica il percorso di boot
e il reporting seriale; test di eccezioni e IDT sono rinviati a M2.

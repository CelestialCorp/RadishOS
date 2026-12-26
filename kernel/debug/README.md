# Debug e diagnostica

La seriale COM1 in polling è il canale di diagnostica primario di M1 ed è
implementata in `kernel/drivers/serial`. `log.c` fornisce livelli
INFO/WARN/ERROR e `format.c` funzioni per numeri decimali ed esadecimali.
La diagnostica non usa allocazione dinamica, lock o interrupt.

I log sono diagnostica di boot, non un ABI stabile.

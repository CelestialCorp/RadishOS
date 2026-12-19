# Kernel

Il codice corrente è un canary freestanding minimo per verificare la pipeline
Clang + LLD e produrre `build/kernel.elf`.

Non costituisce ancora un kernel avviabile: il contratto di boot Limine,
l'inizializzazione della CPU e l'output diagnostico saranno introdotti nella
milestone M1 dopo la definizione dei relativi requisiti.

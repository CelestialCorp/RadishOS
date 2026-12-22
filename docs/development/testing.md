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
- T3 avvia l'immagine M1 in QEMU e controlla il marker seriale sia in BIOS sia in UEFI/OVMF; il modello CPU è esplicitamente `qemu64`.
- T4 verifica in BIOS che l'harness riconosca l'errore intenzionale del kernel test; non è un test di rifiuto di immagini malformate da parte di Limine.
- `test-libk` compila ed esegue test host isolati delle primitive stringa, memoria e formattazione intera.

T5 non è implementato in M1: dipende da IDT/eccezioni in M2.


## Evidenza UEFI e correzione runner — 22 dicembre 2026

Le run 51026485206 e 51026496341 sul commit `086bc0bcf029283f4f2da94c022e2ad666db39b2` hanno confermato T3/T4 BIOS PASS, ma UEFI FAIL prima del boot: il percorso `/usr/share/OVMF/OVMF_CODE.fd` non esisteva nel runner.

Lo script è stato corretto per usare la coppia OVMF `OVMF_CODE_4M.fd`/`OVMF_VARS_4M.fd`, con copia scrivibile delle variabili. I pacchetti OVMF e host sono fissati in `toolchain/versions.mk`. La verifica successiva sul commit `3ee032cc3c91d5ab05bbc20a5245db45d3461d3b` ha superato sia push run `51031023831` sia PR run `51031038875`: T1/T2, verifiche ELF, test host, T3/T4 BIOS e T3 UEFI PASS. L'artefatto CI ID `17535572541` contiene i log seriali e l'evidenza firmware.

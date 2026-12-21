# Strumenti di sviluppo M1

- `build-boot-image.sh`: crea un'ISO ibrida da un kernel ELF e verifica l'archivio Limine tramite SHA-256.
- `qemu-boot-test.sh`: esegue T3/T4 in QEMU e controlla marker seriali ed exit status.
- `verify-boot-elf.sh`: controlla formato ELF, entry point higher-half, richieste Limine e permessi LOAD.
- `check-toolchain.sh`: verifica la versione candidata di Clang/LLD.
- `test-reproducible-build.sh`: confronta due build pulite.
- `test-verify-negative.sh`: verifica che il canary rifiuti un entry point errato.

Gli script non installano strumenti sul sistema host e scrivono gli artefatti sotto `build/`.

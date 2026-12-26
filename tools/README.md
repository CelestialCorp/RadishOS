# Strumenti di sviluppo M1

- `build.sh`: esegue build, verifiche ELF, test host, riproducibilità e suite QEMU M1.
- `run.sh`: avvia l'ISO standard in QEMU con modello CPU `qemu64` e seriale su terminale.
- `check-format.sh`: controlla whitespace e formattazione di base dei sorgenti tracciati.
- `build-boot-image.sh`: crea un'ISO ibrida da un kernel ELF e verifica l'archivio Limine tramite SHA-256.
- `qemu-boot-test.sh`: esegue T3/T4 BIOS e T3 UEFI/OVMF, controllando marker seriali ed exit status.
- `verify-boot-elf.sh`: controlla formato ELF, entry point higher-half, richieste Limine, segmenti e istruzioni non ammesse.
- `check-toolchain.sh`: verifica la versione fissata di Clang/LLD.
- `test-reproducible-build.sh`: confronta due build pulite.
- `test-verify-negative.sh`: verifica che il canary rifiuti un entry point errato.
- `test-verify-boot-elf-negative.sh`: verifica il rifiuto di fixture ELF SIMD/FPU e PT_INTERP.
- `test/run-tests.sh`: coordina i controlli M1.
- `test/qemu-test.sh`: wrapper della suite QEMU.
- `test/serial-check.py`: verifica marker seriali.
- `test/decode-qemu-exit.py`: decodifica l'exit status di `isa-debug-exit`.

Gli script non installano strumenti sul sistema host e scrivono gli artefatti sotto `build/`. Eseguire gli script shell con `bash` e gli script Python con `python3`.

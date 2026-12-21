# ADR 0013 — Toolchain LLVM/Clang + LLD

- **Stato:** Accepted per la famiglia; versione ufficiale ancora Open.
- **Data:** 2026-12-21 (aggiornamento)
- **Autorità:** approvazione esplicita del fondatore del 2026-12-19.
- **Milestone:** M0 (decisione e pinning); M1 (integrazione build).

## Contesto
RadishOS richiede una toolchain freestanding per x86-64, coerente tra sviluppo
locale e CI e non dipendente implicitamente dall'host.

## Decisione approvata
Adottare **LLVM/Clang + LLD**. Le versioni esatte devono essere fissate.
Accepted riguarda soltanto la famiglia: non approva versione, immagine,
digest o sistema di distribuzione.

## Candidata tecnica per la verifica
È stata selezionata **LLVM/Clang/LLD 23.1.8** come candidata T1/T2, non come
pin approvato. È una release upstream del 15 dicembre 2026 che include Clang
e LLD e pubblica pacchetti Linux x86-64 con digest SHA-256.

La candidata è in `toolchain/versions.mk`. La CI usa i pacchetti LLVM apt
per Ubuntu 24.04 e verifica che Clang e LLD riportino esattamente 23.1.8.
Il digest registrato riguarda l'archivio upstream, non i pacchetti apt.
Compatibilità con RadishOS non ancora dimostrata finché il workflow non
completa T1/T2.

## Dettagli aperti
- Approvazione o rifiuto della candidata 23.1.8.
- Versione esatta dei pacchetti host e snapshot immutabile del runner.
- Metodo definitivo di distribuzione e verifica d'integrità.
- Versione GNU Make e GNU readelf da fissare.
- Procedura di aggiornamento senza perdere riproducibilità.

## Conseguenze
- Non usare implicitamente Clang/LLD host come versione ufficiale.
- T1 dimostra la produzione dell'ELF freestanding atteso.
- T2 verifica riproducibilità.
- Cambiare famiglia LLVM/Clang + LLD richiede nuova approvazione.
- Promuovere la candidata richiede approvazione esplicita e aggiornamento ADR.

## Evidenze
- Approvazione del fondatore della famiglia LLVM/Clang + LLD, 2026-12-19.
- Release upstream: https://github.com/llvm/llvm-project/releases/tag/llvmorg-23.1.8
- Archivio Linux x86-64 SHA-256: `086f7f95f2273575072ad9adaabb5336eaa81ea3a9636543c08ef956de4e3d9e`.
- Test storici Clang/LLD 17.0.0 e 17.0.6 non sono il pin ufficiale.

# ADR 0013 — Toolchain LLVM/Clang + LLD

- **Stato:** Accepted.
- **Decisione di chiusura M0:** il fondatore ha autorizzato la chiusura definitiva dei punti M0 residui il 2026-12-22; la candidata LLVM/Clang/LLD 23.1.8 è promossa a pin ufficiale per il target x86-64.
- **Data:** 2026-12-21 (aggiornamento)
- **Autorità:** approvazione esplicita del fondatore del 2026-12-19.
- **Milestone:** M0 (decisione e pinning); M1 (integrazione build).

## Contesto
RadishOS richiede una toolchain freestanding per x86-64, coerente tra sviluppo
locale e CI e non dipendente implicitamente dall'host.

## Decisione approvata
Adottare **LLVM/Clang + LLD**, fissando **LLVM/Clang/LLD 23.1.8** come versione ufficiale iniziale per il target x86-64.

Il lock operativo è registrato in `toolchain/versions.mk`: release/tag upstream, SHA-256 dell'archivio Linux x86-64, versione apt esatta di clang-23/lld-23/llvm-23, binutils e Make. Il digest dell'archivio upstream non è il digest dei pacchetti apt.

## Candidata tecnica per la verifica
È stata selezionata **LLVM/Clang/LLD 23.1.8** come pin ufficiale dopo la verifica di compatibilità T1/T2 in CI. È una release upstream del 15 dicembre 2026 che include Clang
e LLD e pubblica pacchetti Linux x86-64 con digest SHA-256.

La candidata è in `toolchain/versions.mk`. Per Ubuntu 24.04 la CI installa
le versioni apt esatte di clang-23, lld-23, binutils e Make registrate nello
stesso file; controlla inoltre che Clang e LLD riportino 23.1.8. Il digest
registrato riguarda l'archivio upstream, non i pacchetti apt.
La compatibilità iniziale con RadishOS è stata verificata dal workflow T1/T2 sul commit `bf58f2ff164402d899439a01d644a431a0e8e8b0`. Il lock è il pin ufficiale del progetto; la CI di chiusura M0 deve rieseguire T1/T2 sul commit corrente.

## Dettagli aperti
- Snapshot immutabile del runner GitHub-hosted e dei repository apt: non disponibile nel workflow corrente; le versioni installate vengono registrate e questo limite è esplicito.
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

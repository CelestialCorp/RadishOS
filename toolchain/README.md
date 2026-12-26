# Toolchain RadishOS

## Decisione approvata
La famiglia **LLVM/Clang + LLD** e la versione iniziale **23.1.8** sono approvate per il target x86-64 (ADR 0013).

## Pin ufficiale
La versione fissata è **LLVM/Clang/LLD 23.1.8**:
- release upstream: https://github.com/llvm/llvm-project/releases/tag/llvmorg-23.1.8
- tag: `llvmorg-23.1.8`
- data release: 2026-12-15
- piattaforma CI candidata: Ubuntu 24.04 x86-64 con pacchetti LLVM apt ufficiali.
- stato: `Accepted` in `versions.mk`.

La release upstream comprende Clang e LLD. La compatibilità iniziale è stata verificata storicamente con T1/T2; il workflow di chiusura deve rieseguire le prove sul commit corrente.
Il digest SHA-256 in `versions.mk` riguarda l'archivio binario upstream Linux
x86-64, non i pacchetti apt installati dalla CI.

## Host tools
GNU Make e GNU readelf sono strumenti host-side. La CI registra le versioni
effettive dei pacchetti. Snapshot immutabile del runner e pin dei pacchetti
host restano aperti.

## Regole
- Non usare implicitamente la versione Clang/LLD installata sull'host come pin.
- `tools/check-toolchain.sh` verifica la versione candidata.
- Ogni aggiornamento della candidata richiede modifiche coordinate a
  `versions.mk`, script e documentazione, seguite da T1/T2.
- Gli aggiornamenti del pin richiedono approvazione e aggiornamento dell'ADR 0013.

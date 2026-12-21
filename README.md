# RadishOS

RadishOS è un progetto sperimentale di sistema operativo per x86-64.

## Stato del progetto

**M0 è in lavorazione e non è ancora chiusa.** Il repository contiene un canary
freestanding per verificare la pipeline compiler/linker. Il canary produce un
ELF64 x86-64, ma non è un'immagine avviabile: non implementa il protocollo
Limine e non rappresenta, da solo, l'avvio di M1.

Il lavoro sul canary è stato mantenuto nel branch
`feature/m1-kernel-canary` per verificare gli strumenti e preparare
l'integrazione successiva. Questo lavoro esplorativo non dichiara M1 avviata
né sostituisce i criteri di uscita M0.

## Build del canary

Prerequisiti e istruzioni: [docs/development/build.md](docs/development/build.md).

```sh
make
make verify
```

La verifica controlla il formato ELF, l'architettura, l'assenza di interprete
dinamico, il simbolo globale `_start`, la corrispondenza con l'entry point ELF
e l'assenza di segmenti LOAD contemporaneamente scrivibili ed eseguibili.

- Documentazione: `docs/`
- Codice canary: `kernel/`
- Script linker del canary: `boot/linker/`
- Informazioni toolchain: [toolchain/README.md](toolchain/README.md)

La famiglia LLVM/Clang + LLD è approvata; le versioni ufficiali e il metodo
ripetibile di pinning restano da fissare. Le versioni installate sull'host non
devono essere interpretate come pin ufficiale.

## Contribuire e segnalare problemi

- [CONTRIBUTING.md](CONTRIBUTING.md): processo di sviluppo, PR e review.
- [CODE_OF_CONDUCT.md](CODE_OF_CONDUCT.md): standard di partecipazione.
- [SECURITY.md](SECURITY.md): segnalazione privata di vulnerabilità.
- [THIRD_PARTY.md](THIRD_PARTY.md): inventario e obblighi delle dipendenze.
- [AGENTS.md](AGENTS.md): istruzioni per gli agenti AI.

La licenza del progetto non è ancora stata scelta. Consulta ADR 0016; la
visibilità pubblica del repository non implica autorizzazione al riuso.

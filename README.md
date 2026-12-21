# RadishOS

RadishOS è un progetto sperimentale di sistema operativo per x86-64.

## Stato del progetto

**M0 è in lavorazione e non è ancora chiusa.** Il repository mantiene un canary
freestanding host-side per T1/T2 e ora contiene anche un percorso M1 separato,
con kernel higher-half, richieste Limine, output seriale e generazione ISO.
L'avvio reale T3/T4 resta in verifica CI: la presenza del codice non equivale
a un boot già dimostrato.

Il lavoro sul canary è stato mantenuto nel branch
`feature/m1-kernel-canary` per verificare gli strumenti e preparare
l'integrazione successiva. Questo lavoro esplorativo non dichiara M1 avviata
né sostituisce i criteri di uscita M0.

## Build del canary e primo boot M1

Prerequisiti e istruzioni: [docs/development/build.md](docs/development/build.md).

```sh
make
make verify
```

La verifica controlla il formato ELF, l'architettura, l'assenza di interprete
dinamico, il simbolo globale `_start`, la corrispondenza con l'entry point ELF
e l'assenza di segmenti LOAD contemporaneamente scrivibili ed eseguibili.

- Documentazione: [docs/README.md](docs/README.md)
- Codice canary: `kernel/`
- Script linker del canary: `boot/linker/`
- Informazioni toolchain: [toolchain/README.md](toolchain/README.md)

La famiglia LLVM/Clang + LLD è approvata; la candidata 23.1.8 resta Proposed.
Anche Limine 12.12.0, base revision 6 e il layout higher-half restano proposte
in attesa di approvazione del fondatore.

Per il percorso M1: consultare [guida QEMU](docs/development/run-qemu.md) e
[roadmap M1](docs/roadmap/m1-boot.md). I target boot-image e qemu-test non
sostituiscono le prove CI richieste.

## Policy del progetto

- [Contribuzione e review](CONTRIBUTING.md)
- [Sicurezza](SECURITY.md)
- [Componenti di terze parti](THIRD_PARTY.md)
- [Codice di condotta](CODE_OF_CONDUCT.md)
- [Changelog](CHANGELOG.md)

La licenza del repository non è ancora stata scelta: consultare ADR 0016.
La visibilità pubblica del repository non equivale a una licenza di riutilizzo.

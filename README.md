# RadishOS

RadishOS è un progetto sperimentale di sistema operativo per x86-64.

## Stato del progetto

**M0 — COMPLETATA** sul commit `2547abb42ff6c82c2ab382dac031478956bf659e`: T1/T2 PASS e workflow GitHub Actions push/PR SUCCESS. Limiti e prossimi obiettivi sono tracciati nella [roadmap generale](docs/roadmap/overview.md). Il repository mantiene un canary
freestanding host-side per T1/T2 e ora contiene anche un percorso M1 separato,
con kernel higher-half, richieste Limine, output seriale e generazione ISO.
Il boot BIOS T3/T4 e il boot UEFI tramite OVMF sono stati verificati in QEMU
nella CI push/PR sul commit `3ee032cc3c91d5ab05bbc20a5245db45d3461d3b`.
La pipeline ha superato T1/T2, test host, verifiche ELF e i tre percorsi di boot.

Il canary T1/T2 e il kernel M1 avviabile sono mantenuti nel branch
`feature/m1-kernel-canary`. L'implementazione M1 è in corso: la verifica tecnica CI è verde, ma la baseline CPU x86-64-v1 proposta in ADR 0017 attende approvazione del fondatore. La chiusura M0 non implica il completamento M1.

## Build del kernel e primo boot M1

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

La toolchain iniziale LLVM/Clang/LLD 23.1.8 è fissata in ADR 0013. Il primo percorso di boot M1 usa Limine v12.12.0, base revision 6 e layout higher-half secondo ADR 0007/0008. Il boot BIOS e UEFI/QEMU sono verificati in CI sul commit indicato; non è una certificazione di hardware fisico.

CI M1: push run [51031023831](https://github.com/CelestialCorp/RadishOS/actions/runs/51031023831), PR run [51031038875](https://github.com/CelestialCorp/RadishOS/actions/runs/51031038875); artefatto [radishos-m1-boot-evidence](https://github.com/CelestialCorp/RadishOS/actions/runs/51031023831/artifacts/17535572541). M1 resta aperta per l'approvazione della baseline CPU e la chiusura formale della PR.

Per il percorso M1: consultare [guida build](docs/development/build.md),
[guida QEMU](docs/development/run-qemu.md), [test](docs/development/testing.md)
e [roadmap M1](docs/roadmap/m1-boot.md). La build è suddivisa in config.mk
e frammenti make/*.mk.

## Policy del progetto

- [Contribuzione e review](CONTRIBUTING.md)
- [Sicurezza](SECURITY.md)
- [Componenti di terze parti](THIRD_PARTY.md)
- [Codice di condotta](CODE_OF_CONDUCT.md)
- [Changelog](CHANGELOG.md)

Licenza: [BSD-2-Clause](LICENSE), copyright © 2026 CelestialCorp. La licenza copre i materiali originali RadishOS; i componenti di terze parti mantengono le proprie licenze (vedere [THIRD_PARTY.md](THIRD_PARTY.md) e ADR 0016).

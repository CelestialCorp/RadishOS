# RadishOS

RadishOS è un progetto sperimentale di sistema operativo per x86-64.

## Stato del progetto

| Milestone | Stato |
| --- | --- |
| M0 — Fondazioni | COMPLETATA |
| M1 — Boot | COMPLETATA nel perimetro documentato |
| M2 — CPU e interrupt | COMPLETATA nel perimetro documentato |
| M3 — Memoria | COMPLETATA nel perimetro documentato |
| M4 — Processi e scheduler | COMPLETATA nel perimetro documentato |
| M5 — User space, IPC, capability, initrd e VirtIO Block | Implementata; verifica finale dopo audit in corso |
| M6 — Servizi (Device Manager, VFS/tmpfs, Supervisor, shell) | **NON COMPLETATA** — remediation in corso; stato e difetti in `docs/roadmap/m6-remediation-report.md` |

Il branch di sviluppo autorizzato è `feature/m1-kernel-canary`. Il codice M5 è stato integrato e pubblicato; la chiusura formale resta subordinata alla verifica finale delle nuove correzioni, ai relativi test CI e alla registrazione delle evidenze. La PR #1 resta Draft e non mergiata; `main` non viene modificato direttamente.

M5 comprende Ring 3, address space user, uaccess, ELF64, syscall ABI v1, IPC sincrono bounded, capability tipizzate con derivazione/revoca, initrd uSTAR con primo init e il percorso bootstrap VirtIO Block.

Limiti dichiarati: nessuna IOMMU o garanzia di isolamento DMA hardware; VirtIO modern-only; driver bootstrap in kernel-space; polling single-CPU senza IRQ VirtIO; nessuna certificazione su hardware fisico. Framework generale driver e servizi M6+ restano fuori ambito.

La roadmap e i criteri di accettazione sono in [docs/README.md](docs/README.md) e [docs/roadmap/overview.md](docs/roadmap/overview.md).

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

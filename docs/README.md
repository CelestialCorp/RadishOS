# Documentazione RadishOS

Questa directory raccoglie le specifiche, le decisioni architetturali (ADR), la
roadmap e le guide di sviluppo. L'indice descrive prima i documenti attualmente
presenti; le sezioni future sono indicate separatamente e non implicano che i
relativi file esistano già.

## Documenti presenti

- `spec/`: specifiche e modelli architetturali attualmente scritti.
- `adr/`: registro ADR; consultare [l'indice ADR](adr/README.md) per distinguere
  i file esistenti dai temi ancora da formalizzare.
- `roadmap/`: pianificazione delle milestone.
- `development/`: guide pratiche disponibili per build, esecuzione, debug e test.

## Documenti di specifica presenti

- [Processo di boot](spec/boot-process.md).
- [Responsabilità e ownership dei dispositivi](spec/device-ownership.md).
- [Strategia dei test](spec/testing-strategy.md).

## Guide disponibili

- [Build del kernel canary](development/build.md).
- [Toolchain](../toolchain/README.md).
- [Responsabilità del kernel](../kernel/README.md).

## Sezioni future

Le directory e i documenti `user/` e `release/`, insieme alle ulteriori
specifiche previste nella struttura complessiva, saranno aggiunti nelle
milestone indicate dalla roadmap. Non sono presentati come contenuti già
implementati.

Le decisioni non ancora approvate devono restare proposte, rinviate o aperte;
un documento pianificato non costituisce di per sé un'ADR approvata.

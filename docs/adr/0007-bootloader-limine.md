# ADR 0007 — Bootloader e contratto Limine

- **Stato:** Proposed
- **Data:** 2026-12-21
- **Ambito:** M1, piattaforma x86-64

## Contesto

RadishOS usa Limine come bootloader iniziale secondo il brief di progetto. Il protocollo richiede un contratto esplicito tra loader e kernel; non è sufficiente produrre un ELF freestanding.

## Proposta

- Usare il protocollo Limine con richieste delimitate.
- Richiedere base revision 6.
- Fissare il riferimento della specifica al commit registrato in toolchain/versions.mk.
- Produrre un ELF64 x86-64 non rilocabile con segmenti higher-half a partire da 0xffffffff80000000.
- Usare un'immagine ibrida BIOS/UEFI per i test iniziali.

## Conseguenze

- Il kernel deve verificare che la base revision richiesta sia stata accettata prima di proseguire.
- Lo stack iniziale fornito dal bootloader viene sostituito con uno stack di proprietà del kernel prima della chiamata C.
- La GDT del bootloader e le risposte Limine restano intoccate e non vengono reclamate in M1.
- La diagnostica seriale è responsabilità del kernel; il framebuffer resta opzionale.
- La base revision e il layout higher-half restano proposte fino all'approvazione del fondatore.

## Riferimenti

- https://github.com/Limine-Bootloader/limine-protocol/blob/877c2d4c50e170575f8b8e7fbf7b8fa89b1dc157/PROTOCOL.md
- https://github.com/Limine-Bootloader/Limine/releases/tag/v12.12.0

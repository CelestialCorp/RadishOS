# M2 — CPU, eccezioni e interrupt

**Stato: COMPLETATA — 2026-12-22.** Tutti i criteri obbligatori M2 sono implementati e verificati sul commit 861d10654ed1dba4b57a1f6a9ca0492b4ea0fafc. La chiusura riguarda il perimetro descritto in questa roadmap e le configurazioni QEMU/OVMF provate; non certifica hardware fisico.

## Perimetro consegnato

- CPUID e accesso MSR con controllo della feature MSR.
- Modulo CPU cpu.c/cpu.h: vendor, brand, family/model/stepping, larghezze indirizzi e feature principali.
- GDT kernel con segmenti ring 0 e TSS a 64 bit.
- TSS con RSP0, stack IST per double fault/NMI/machine check e I/O bitmap disabilitata.
- IDT con 256 gate presenti e stub Assembly con frame normalizzato.
- Dispatcher eccezioni: gestione diagnostica controllata di #BP e #UD; eccezioni non autorizzate fatali.
- PIC 8259 rimappato a 0x20/0x28 e mascherato, con verifica delle maschere.
- Local APIC: xAPIC MMIO uncacheable verificato e percorso x2APIC MSR condizionale.
- Calibrazione PIT channel 2 e timer periodico Local APIC su vector 64, con EOI.
- Abilitazione IF solo dopo l'installazione e verifica delle strutture e del timer.
- Debug QEMU/GDB e smoke test della porta remota.
- Workflow dedicato .github/workflows/tests.yml.

## Criteri di accettazione

1. [x] GDT caricata; SGDT, selettori CS/DS/SS e TR verificati.
2. [x] Descrittore TSS verificato, incluse base/limit, RSP0, IST e I/O bitmap.
3. [x] Tutti i 256 gate IDT presenti, selector e tipo verificati tramite SIDT.
4. [x] Stub per eccezioni con e senza error code; frame normalizzato.
5. [x] T5: int3 raggiunge vector 3, valida il frame e riprende.
6. [x] Test controllato ud2: vector 6, frame verificato, RIP avanzato di due byte e ripresa.
7. [x] Test negativo: ud2 non armato resta fatale e produce il marker di panic previsto.
8. [x] PIC rimappato e completamente mascherato; readback delle maschere verificato.
9. [x] APIC capability e IA32_APIC_BASE controllati; mapping xAPIC UC installato e verificato senza un VMM generale.
10. [x] PIT calibrato; timer Local APIC consegna almeno tre tick; EOI verificato dal proseguimento della sequenza periodica.
11. [x] IF abilitato soltanto dopo inizializzazione e verifica dei percorsi interrupt.
12. [x] BIOS e UEFI/OVMF positivi; test negativo del kernel e test negativo eccezione superati.
13. [x] T1/T2 e test host M1 restano verdi.
14. [x] Debug QEMU/GDB verificato con smoke test del listener remoto.
15. [x] Log, hash e artefatti CI conservati.

## Evidenze CI finali

Commit di implementazione verificato: 861d10654ed1dba4b57a1f6a9ca0492b4ea0fafc.

| Pipeline | Run | Risultato |
| --- | --- | --- |
| Build, push | [#503](https://github.com/CelestialCorp/RadishOS/actions/runs/51153037010) | SUCCESS |
| Build, pull request | [#504](https://github.com/CelestialCorp/RadishOS/actions/runs/51153055924) | SUCCESS |
| M2 tests, push | [#9](https://github.com/CelestialCorp/RadishOS/actions/runs/51153037112) | SUCCESS |
| M2 tests, pull request | [#10](https://github.com/CelestialCorp/RadishOS/actions/runs/51153055755) | SUCCESS |

Artefatti:
- [Build evidence push](https://github.com/CelestialCorp/RadishOS/actions/runs/51153037010/artifacts/17587213551), SHA-256 e63b9a03a67bc598fefe70e17412d1a95e452fd87ab7008d23a69d29c35d6fa4.
- [M2 evidence push](https://github.com/CelestialCorp/RadishOS/actions/runs/51153037112/artifacts/17588440253), SHA-256 e0b34d4e40a7de6dd2318a257108b633c002794b4c3de19595b4520769614a9a.
- [M2 evidence pull request](https://github.com/CelestialCorp/RadishOS/actions/runs/51153055755/artifacts/17585519138), SHA-256 b5604535784b1cbe6f27f9e811ae99df82f6374eb3ee96f9a21c52516bbe88fc.

I log BIOS e UEFI contengono tutti i marker positivi RADISHOS:M2:CPU:PASS, TABLES:PASS, T5:PASS, UD2:PASS, TIMER:PASS e RADISHOS:BOOT:PASS. Il test negativo del kernel restituisce il marker FAIL:INJECTED; il test #UD non armato registra EXCEPTION:FATAL e panic, con timeout atteso del guest.

## Limiti e note non bloccanti

- Il profilo QEMU normativo qemu64 non espone x2APIC: la CI esercita quindi il percorso xAPIC. Il percorso x2APIC è condizionale e include controlli di readback, ma non è stato eseguito dal runner TCG.
- La mappatura xAPIC è limitata al singolo device page; non introduce PMM o VMM generale. Un layout page-table non gestibile dal mapper ristretto viene rifiutato in sicurezza.
- IOAPIC, SMP, scheduler, context switch, FPU/SSE ownership, PMM/VMM generale, demand paging, ring 3 e syscall restano fuori da M2.
- QEMU/OVMF non certifica hardware fisico.
- GitHub Actions segnala warning di deprecazione Node.js 20 nelle action di checkout/upload; non sono errori del kernel e non hanno fatto fallire le pipeline.

## Stato repository

- Branch: feature/m1-kernel-canary.
- PR #1: Draft, aperta e non mergiata.
- Nessuna modifica diretta a main; nessun merge eseguito.
- M3 può iniziare sullo stesso branch/PR secondo il workflow di progetto.

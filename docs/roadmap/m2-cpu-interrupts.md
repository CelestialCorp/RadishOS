# M2 — CPU, eccezioni e interrupt

**Stato: COMPLETATA — 2026-12-22.** Tutti i criteri obbligatori M2 sono implementati e verificati sul commit cebf9f96001139b9b72aa4cc7300374790c00ede. La chiusura riguarda il perimetro descritto in questa roadmap e le configurazioni QEMU/OVMF provate; non certifica hardware fisico.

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

Commit di implementazione verificato: cebf9f96001139b9b72aa4cc7300374790c00ede.

| Pipeline | Run | Risultato |
| --- | --- | --- |
| Build, push | [#513](https://github.com/CelestialCorp/RadishOS/actions/runs/51155746440) | SUCCESS |
| Build, pull request | [#514](https://github.com/CelestialCorp/RadishOS/actions/runs/51155762391) | SUCCESS |
| M2 tests, push | [#19](https://github.com/CelestialCorp/RadishOS/actions/runs/51155746422) | SUCCESS |
| M2 tests, pull request | [#20](https://github.com/CelestialCorp/RadishOS/actions/runs/51155762225) | SUCCESS |

Artefatti:
- [Build evidence push](https://github.com/CelestialCorp/RadishOS/actions/runs/51155746440/artifacts/17587373040), SHA-256 725db1dd58694189a5946e35aa20e040ec66320cfb155c16177404a0858bb9d0.
- [Build evidence pull request](https://github.com/CelestialCorp/RadishOS/actions/runs/51155762391/artifacts/17588368385), SHA-256 fbc359c12b0eae492ae37266d4975268ed67b94fa171c72d2eb1a57f2c13e410.
- [M2 evidence push](https://github.com/CelestialCorp/RadishOS/actions/runs/51155746422/artifacts/17587802401), SHA-256 507515c601fe0b74fadeff91d230000f6eab34db6bd53c5ca7148bfc68ec83f4.
- [M2 evidence pull request](https://github.com/CelestialCorp/RadishOS/actions/runs/51155762225/artifacts/17586763968), SHA-256 b39a7c4db6d79494af57a2187261b94f628fdf74cac0c839897f8cfd7e893aab.

I log BIOS e UEFI contengono tutti i marker positivi RADISHOS:M2:CPU:PASS, TABLES:PASS, T5:PASS, UD2:PASS, TIMER:PASS e RADISHOS:BOOT:PASS. Il test negativo del kernel restituisce FAIL:INJECTED. Il test #UD non armato registra EXCEPTION:FATAL e PANIC; il timeout guest di cinque secondi è il risultato atteso. Il log qemu-debug-smoke.log conferma la disponibilità del listener GDB locale su 127.0.0.1:1234.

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

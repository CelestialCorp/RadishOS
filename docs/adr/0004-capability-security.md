# ADR 0004 — Modello di sicurezza capability-based

- **Stato:** Accepted (modello base M5).
- **Milestone:** M5.
- **Autorità:** approvato dal fondatore il 2026-12-23.

## Contesto
I processi user-space non devono accedere a risorse kernel tramite identificatori indovinabili o privilegi impliciti.

## Decisione
M5 usa capability tipizzate:
- Ogni capability identifica un oggetto kernel e un insieme esplicito di diritti.
- I processi accedono tramite handle locali alla propria handle table; un handle non è un puntatore kernel.
- Ogni lookup verifica validità, generazione, tipo, stato dell'oggetto e diritti richiesti.
- La derivazione crea solo capability con un sottoinsieme stretto dei diritti sorgente.
- La revoca invalida la capability sorgente e tutte le discendenti nella derivation tree.
- Reference counting e lifetime degli oggetti sono indipendenti dalla validità degli handle.
- Il trasferimento IPC è esplicito, autorizzato e validato dal kernel.
- Errori di autorizzazione falliscono chiusi.

## Modello di minaccia
Si assume che un processo Ring 3 possa essere malformato o compromesso e tenti handle invalidi, parametri ostili, diritti eccessivi o capability revocate. Kernel e codice privilegiato restano trusted computing base. M5 non protegge da kernel compromesso, firmware ostile o DMA arbitrario non confinato.

Le capability forniscono confinamento logico, non isolamento DMA hardware. Quest'ultimo richiede IOMMU configurata e verificata.

## Alternative considerate
Identificatori globali senza diritti e ACL centralizzate non sono il modello primario. Sono scelte capability tipizzate e derivabili per enforcement esplicito.

## Conseguenze
Testare handle stale/invalidi, tipo errato, diritti mancanti, escalation, revoca ricorsiva e lifetime. Le capability di dispositivo specificano intervalli e operazioni consentite. Nessun accesso DMA diretto user-space senza IOMMU.

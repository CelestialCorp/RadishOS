# Protocollo test seriale e QEMU — M1

## Scopo

Definisce i marker e gli exit status usati dall'harness M1. I marker sono
parte del protocollo di test, non un'ABI pubblica di RadishOS.

## Trasporto

- Output: UART COM1, 16550-compatible, 115200 baud, 8N1, polling.
- QEMU: dispositivo `isa-debug-exit` all'indirizzo I/O `0xf4`, dimensione 4 byte.
- Il runner cattura la seriale in un file e applica un timeout host di 30 secondi.

## Codici di uscita

QEMU `isa-debug-exit` restituisce `(value << 1) | 1` al processo host.

| Caso | Valore kernel | Exit host | Marker richiesto |
|---|---:|---:|---|
| T3 positivo | `0x10` | 33 | `RADISHOS:BOOT:PASS` |
| T4 errore iniettato | `0x11` | 35 | `RADISHOS:BOOT:FAIL:INJECTED` |
| Boot info non valido | `0x12` | 37 | Il test fallisce per exit status non atteso |

Il runner richiede sia l'exit status esatto sia il marker corrispondente.
Un marker senza exit status corretto, o viceversa, non costituisce PASS.

## Limiti

- T4 verifica il rilevamento dell'errore intenzionale del kernel test.
- T4 non verifica il rifiuto di un'immagine malformata da parte di Limine.
- Il test QEMU corrente verifica il percorso BIOS; il boot UEFI richiede una
  prova separata con firmware UEFI.
- I marker non sostituiscono log strutturati o un protocollo diagnostico ABI.

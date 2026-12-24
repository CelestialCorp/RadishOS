# Ownership dei dispositivi — matrice iniziale

**Stato:** principi M0 mantenuti; decisioni ristrette M5 approvate da ADR 0006. Implementazione M5: il solo percorso VirtIO Block bootstrap vive in kernel space con DMA su buffer kernel dedicati (ownership/direzione/ciclo di vita espliciti), i processi user-space ricevono solo capability `RADISH_OBJECT_DEVICE` con diritto QUERY per `device_query` (nessun registro, IRQ o buffer DMA), e l'IOMMU resta assente: isolamento DMA hardware non rivendicato.

## Principi approvati e limiti

- Per M5 è approvato solo il driver bootstrap VirtIO Block in kernel space; la collocazione generale resta Deferred.
- L'IOMMU non è un blocco per M0–M4; i requisiti di sicurezza IOMMU/DMA devono essere definiti per M5.
- Non dichiarare isolamento DMA hardware in assenza di una configurazione IOMMU effettivamente attiva e verificata.

Questi vincoli non autorizzano a presumere che i driver siano già isolati o che l'accesso diretto ai dispositivi da user space sia sicuro.

## Distinzioni di sicurezza

Usare termini distinti per tre proprietà:

1. **Robustezza:** il sistema rileva errori e impedisce che una richiesta malformata corrompa strutture interne.
2. **Confinamento logico:** il kernel controlla quali componenti possono richiedere operazioni e quali intervalli/risorse sono loro assegnati.
3. **Isolamento DMA hardware:** il dispositivo non può accedere a memoria fuori dalle regioni autorizzate perché una IOMMU è configurata e attiva.

Le prime due proprietà non dimostrano la terza.

## Matrice per fase

| Risorsa | M0 | M1–M4 | Da definire per M5 |
| --- | --- | --- | --- |
| IRQ | Definire i concetti e le responsabilità; nessuna API driver definitiva. | Il kernel inizializza e gestisce gli interrupt architetturali secondo M2; il modello di assegnazione ai driver resta da decidere. | Definire registrazione, mascheramento, ack, consegna e revoca se i driver sono isolati. |
| MMIO | Definire che gli intervalli sono risorse esplicite e non puntatori arbitrari. | Nessun accesso generale user-space previsto prima di un modello di memoria e privilegi adeguato. | Definire chi mappa, valida, limita e revoca gli intervalli. |
| DMA | Nessuna pretesa di isolamento hardware. | Nessun DMA generalizzato prima del modello approvato. | Buffer kernel dedicati, ownership/direzione/allineamento/lifetime espliciti; senza IOMMU nessuna pretesa di isolamento hardware e nessun buffer DMA user-space. |
| UART bootstrap | Percorso diagnostico kernel M1. | Output seriale per debug e test. | Resta percorso bootstrap kernel; non decide il modello generale driver. |
| Framebuffer | Risorsa opzionale. | Accesso limitato al percorso grafico bootstrap M1. | Eventuale capability/mapping futuro secondo ADR driver, non incluso nel percorso VirtIO Block. |

La matrice è una classificazione di fase e non una decisione sulla collocazione definitiva dei driver.

## Domande architetturali ancora aperte

- Quale componente possiede la registrazione e la mascheratura degli IRQ?
- Il kernel espone MMIO tramite capability, handle o altro contratto?
- Come si trasferisce la proprietà dei buffer DMA tra kernel, driver e dispositivo?
- Quale comportamento è richiesto quando l'IOMMU non è disponibile o non è attiva?
- Quali dispositivi bootstrap restano nel kernel e per quanto tempo?

Per il solo percorso bootstrap M5 si applica ADR 0006: driver kernel-space ristretto, DMA su buffer kernel dedicati e nessuna pretesa IOMMU. La collocazione generale resta aperta e richiede un ADR dedicato prima di un framework driver completo.

## Criteri minimi prima di M5

- [ ] Ogni dispositivo ha un proprietario logico esplicito.
- [ ] Ogni accesso IRQ/MMIO/DMA ha un'autorità che lo concede e lo revoca.
- [ ] Le capability, se adottate, specificano diritti e limiti senza essere confuse con l'isolamento hardware DMA.
- [ ] I buffer DMA hanno ciclo di vita, mapping e sincronizzazione documentati.
- [ ] Il requisito IOMMU è verificabile e non formulato come semplice presenza nominale del dispositivo.
- [x] Il percorso VirtIO Block bootstrap M5 è kernel-space ristretto (ADR 0006); la collocazione generale resta Deferred.

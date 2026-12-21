# Ownership dei dispositivi — matrice iniziale

**Stato:** specifica di confine M0; non decide la collocazione definitiva dei driver.

## Principi approvati e limiti

- La scelta tra driver kernel-space e user-space è rinviata a una valutazione dedicata.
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
| DMA | Nessuna pretesa di isolamento hardware; nessun requisito DMA anticipato. | Non usare DMA come se fosse confinato dall'assenza di IOMMU. | Definire allocazione buffer, mapping, ownership, sincronizzazione, limiti e requisiti IOMMU. |
| UART bootstrap | Documentare il percorso diagnostico M1; il driver iniziale può essere parte del kernel bootstrap senza decidere l'architettura finale dei driver. | Output seriale per debug e test. | Valutare se e come trasferire la gestione a un driver isolato. |
| Framebuffer | Trattarlo come risorsa opzionale. | L'accesso è limitato al percorso grafico bootstrap M1; assenza della risposta non deve bloccare il boot. | Definire capability e mapping solo quando esiste il modello di sicurezza. |

La matrice è una classificazione di fase e non una decisione sulla collocazione definitiva dei driver.

## Domande architetturali ancora aperte

- Quale componente possiede la registrazione e la mascheratura degli IRQ?
- Il kernel espone MMIO tramite capability, handle o altro contratto?
- Come si trasferisce la proprietà dei buffer DMA tra kernel, driver e dispositivo?
- Quale comportamento è richiesto quando l'IOMMU non è disponibile o non è attiva?
- Quali dispositivi bootstrap restano nel kernel e per quanto tempo?

Le risposte devono essere raccolte in un ADR dedicato prima che M5 renda irreversibili le API.

## Criteri minimi prima di M5

- [ ] Ogni dispositivo ha un proprietario logico esplicito.
- [ ] Ogni accesso IRQ/MMIO/DMA ha un'autorità che lo concede e lo revoca.
- [ ] Le capability, se adottate, specificano diritti e limiti senza essere confuse con l'isolamento hardware DMA.
- [ ] I buffer DMA hanno ciclo di vita, mapping e sincronizzazione documentati.
- [ ] Il requisito IOMMU è verificabile e non formulato come semplice presenza nominale del dispositivo.
- [ ] La scelta driver kernel/user-space è approvata separatamente e non dedotta da questa matrice.

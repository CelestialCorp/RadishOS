# Boot kernel

Il sottosistema boot traduce le risposte del bootloader in dati posseduti dal
kernel. M1 richiede bootloader info, HHDM, paging mode e memory map.

`limine_requests.c` dichiara richieste protocollo e marker. Le strutture ABI
sono limitate alle richieste usate e sono allineate alla specifica Limine
registrata in `toolchain/versions.mk`.

`boot_info_init()` valida le risposte essenziali, copia nome/versione del
bootloader in buffer statici e invoca `memory_map_init()`. La memory map viene
copiata in un array statico con capacità limitata; nessun puntatore alle
strutture di risposta Limine viene conservato nell'interfaccia normalizzata.

Le regioni bootloader-reclaimable non vengono liberate in M1. La copia dei
metadati non autorizza ancora un allocatore a riutilizzare tali pagine.

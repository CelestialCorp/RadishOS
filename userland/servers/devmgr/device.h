#ifndef RADISHOS_SERVERS_DEVMRG_DEVICE_H
#define RADISHOS_SERVERS_DEVMRG_DEVICE_H

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <abi/syscall.h>
#include <abi/capability.h>
#include <shared/protocol.h>

/* Stato del dispositivo nel registry del Device Manager. */
typedef enum {
    DEV_STATE_NEW = 0,         /* scoperto, non ancora valutato */
    DEV_STATE_PROBING = 1,     /* probe del driver in corso */
    DEV_STATE_BOUND = 2,       /* driver associato, dispositivo operativo */
    DEV_STATE_ONLINE = 3,      /* dispositivo online e disponibile */
    DEV_STATE_OFFLINE = 4,     /* dispositivo disabilitato (es. errore) */
    DEV_STATE_FAILED = 5,      /* errore irreversibile */
    DEV_STATE_REMOVING = 6,    /* rimozione in corso */
} device_state_t;

/* Descrittore di dispositivo nel registry del devmgr. */
typedef struct device {
    struct device *next;
    uint32_t id;               /* identificatore univoco nel registry */
    device_state_t state;
    uint32_t type;             /* RADISH_DEVICE_* */
    uint32_t flags;

    /* Identificazione PCI (quando applicabile). */
    uint8_t pci_bus;
    uint8_t pci_device;
    uint8_t pci_function;
    uint16_t pci_vendor_id;
    uint16_t pci_device_id;
    uint8_t pci_class_code;
    uint8_t pci_subclass;

    /* Risorse hardware (validate, non direttamente accessibili). */
    uint64_t bar[6];
    uint32_t gsi;

    /* Capability device associata (concede diritti limitati). */
    radish_handle_t cap_handle; /* handle locale del server devmgr */
    bool cap_granted;

    /* Driver bound (handle endpoint del driver, se noto). */
    radish_handle_t driver_endpoint;
    bool driver_bound;
} device_t;

/* Numero massimo di dispositivi tracciati. */
#define DEVICE_MAX 64u

extern device_t g_devices[DEVICE_MAX];
extern uint32_t g_device_count;

/* Registrare un dispositivo scoperto nel registry. Restituisce l'indice
 * o DEVICE_MAX se pieno. */
uint32_t device_register(uint32_t type, uint32_t flags,
                         uint8_t bus, uint8_t dev, uint8_t fn,
                         uint16_t vendor, uint16_t device_id,
                         uint8_t class_code, uint8_t subclass,
                         const uint64_t *bar, uint32_t gsi);

/* Trovare un dispositivo per indice. */
device_t *device_get(uint32_t index);

/* Trovare un dispositivo per identificatore PCI. */
device_t *device_find_pci(uint8_t bus, uint8_t dev, uint8_t fn);

/* Impostare lo stato di un dispositivo. */
bool device_set_state(device_t *dev, device_state_t state);

/* Associare un driver (endpoint) a un dispositivo. */
bool device_bind_driver(device_t *dev, radish_handle_t driver_endpoint);

/* Revocare tutte le risorse di un dispositivo (crash driver). */
void device_unbind_all(device_t *dev);

#endif /* RADISHOS_SERVERS_DEVMRG_DEVICE_H */

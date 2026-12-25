#ifndef RADISHOS_SERVERS_DEVMRG_DRIVER_H
#define RADISHOS_SERVERS_DEVMRG_DRIVER_H

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <abi/syscall.h>
#include <abi/capability.h>

/* Descrittore di un driver registrato presso il devmgr. */
typedef struct driver {
    struct driver *next;
    uint32_t id;
    char name[32];
    /* Tipi di dispositivo che il driver dichiara di supportare. */
    uint32_t supported_types[8];
    uint32_t supported_type_count;
    /* Endpoint IPC del driver (per notifiche di probe/binding). */
    radish_handle_t endpoint;
    bool registered;
} driver_t;

#define DRIVER_MAX 16u

extern driver_t g_drivers[DRIVER_MAX];
extern uint32_t g_driver_count;

/* Registrare un driver. Restituisce l'indice o DRIVER_MAX se pieno. */
uint32_t driver_register(const char *name,
                         const uint32_t *supported_types,
                         uint32_t supported_type_count,
                         radish_handle_t endpoint);

/* Trovare un driver per indice. */
driver_t *driver_get(uint32_t index);

/* Trovare un driver che supporti un dato tipo di dispositivo. */
driver_t *driver_find_for_type(uint32_t type);

/* Deregistrare un driver (crash o rimozione). */
void driver_unregister(driver_t *drv);

#endif /* RADISHOS_SERVERS_DEVMRG_DRIVER_H */

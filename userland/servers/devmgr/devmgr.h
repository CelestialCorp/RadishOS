#ifndef RADISHOS_SERVERS_DEVMRG_DEVMRG_H
#define RADISHOS_SERVERS_DEVMRG_DEVMRG_H

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <abi/syscall.h>
#include <abi/capability.h>

/* Avvia il Device Manager server: enumerazione PCI, creazione endpoint
 * IPC, loop di gestione messaggi da driver e client. Non ritorna. */
void devmgr_main(void);

#endif /* RADISHOS_SERVERS_DEVMRG_DEVMRG_H */

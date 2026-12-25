#ifndef RADISHOS_SERVERS_DEVMRG_DEVMRG_H
#define RADISHOS_SERVERS_DEVMRG_DEVMRG_H

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <abi/syscall.h>
#include <abi/capability.h>

/* Avvia il Device Manager server: enumerazione PCI, creazione endpoint
 * IPC, loop di gestione messaggi da driver e client. Non ritorna.
 *
 * Wire protocol (server-internal, not a kernel ABI): every request is
 * one IPC message (header + payload) and must transfer a SEND-only
 * reply capability in hdr->cap_handle (ADR 0020). The server answers
 * with a single header+payload message through that capability and
 * then closes the received handle. Requests without a usable reply
 * capability are dropped.
 *   DRIVER_REGISTER (1): payload = name '\0', u32 type_count,
 *                        u32 types[type_count] (1..8).
 *                        Reply payload: int64 status (0 ok, <0 error).
 *   DEVICE_LIST (5):     no payload. Reply payload: u32 device count.
 * Message types and probe/bind flows beyond registration and listing
 * are DEFERRED: no long-lived driver channel protocol exists yet, so
 * a registered driver's endpoint stays RADISH_HANDLE_INVALID. */
void devmgr_main(void);

#endif /* RADISHOS_SERVERS_DEVMRG_DEVMRG_H */

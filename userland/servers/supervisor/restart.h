#ifndef RADISHOS_SERVERS_SUPERVISOR_RESTART_H
#define RADISHOS_SERVERS_SUPERVISOR_RESTART_H

#include <stdbool.h>
#include <stdint.h>
#include "supervisor.h"

/* Valutare se un servizio fallito deve essere riavviato secondo la
 * policy. Restituisce true se il restart è consentito. */
bool restart_should_retry(const service_t *svc);

/* Eseguire il restart di un servizio (transizione a RESTARTING, poi
 * tentativo di avvio). Restituisce true se avviato con successo. */
bool restart_service(service_t *svc);

#endif /* RADISHOS_SERVERS_SUPERVISOR_RESTART_H */

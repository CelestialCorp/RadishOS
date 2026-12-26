#ifndef RADISHOS_SERVERS_SUPERVISOR_SERVICE_H
#define RADISHOS_SERVERS_SUPERVISOR_SERVICE_H

#include <stdbool.h>
#include <stdint.h>
#include "supervisor.h"

/* Lista globale dei servizi (definita in supervisor.c). */
extern service_t g_services[SUPERVISOR_MAX_SERVICES];
extern uint32_t g_service_count;

/* Trasferire un servizio a un nuovo stato, registrando la transizione. */
bool svc_transition(service_t *svc, svc_state_t new_state);

/* Verificare se tutte le dipendenze del servizio sono in stato RUNNING. */
bool svc_dependencies_satisfied(const service_t *svc);

/* Contare i servizi in uno stato dato. */
uint32_t svc_count_in_state(svc_state_t state);

#endif /* RADISHOS_SERVERS_SUPERVISOR_SERVICE_H */

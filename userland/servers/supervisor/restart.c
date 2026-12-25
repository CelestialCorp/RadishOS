#include "restart.h"
#include "supervisor.h"

#include <abi/errors.h>
#include "radish.h"

static void restart_log(const char *msg)
{
    printf("[supervisor:restart] %s\n", msg);
}

bool restart_should_retry(const service_t *svc)
{
    if (svc == 0) return false;
    if (svc->restart_policy == SVC_RESTART_NO) return false;
    if (svc->restart_policy == SVC_RESTART_ALWAYS) return true;
    if (svc->restart_policy == SVC_RESTART_ON_FAILURE) {
        return svc->restart_count < svc->max_restart_attempts;
    }
    return false;
}

bool restart_service(service_t *svc)
{
    if (svc == 0) return false;
    if (!restart_should_retry(svc)) return false;

    restart_log("restarting service: ");
    restart_log(svc->name);

    svc->restart_count++;
    svc->state = SVC_STATE_RESTARTING;

    /* Tentativo di avvio: per M6, il supervisor avvia il servizio
     * tramite syscall di spawn se disponibile, oppure registra
     * l'intenzione di avvio. Qui segnaliamo lo stato RESTARTING. */
    printf("[supervisor:restart] service %s attempt %u/%u\n",
           svc->name, svc->restart_count, svc->max_restart_attempts);

    /* Per M6, senza syscall di spawn, il supervisor segna il servizio
     * come RESTARTING e lo lascia in attesa che il kernel o un altro
     * componente lo avvii. In un'implementazione completa, qui si
     * chiamerebbe process_spawn(). */
    svc->state = SVC_STATE_FAILED;
    return false;
}

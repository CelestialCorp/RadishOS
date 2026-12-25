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

    printf("[supervisor:restart] service %s attempt %u/%u\n",
           svc->name, svc->restart_count, svc->max_restart_attempts);

    /* No process-spawn contract exists yet (ADR 0020, open questions),
     * so a restart attempt cannot create a process. The attempt is
     * counted and logged, and the service honestly stays FAILED:
     * RESTARTING is transited through only as the attempt marker, no
     * kernel/other component is waiting to start it. */
    svc->state = SVC_STATE_FAILED;
    return false;
}

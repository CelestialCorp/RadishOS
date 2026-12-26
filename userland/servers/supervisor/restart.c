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

    svc->state = SVC_STATE_RESTARTING;
    if (!supervisor_start_service(svc->id)) {
        svc->state = SVC_STATE_FAILED;
        return false;
    }
    svc->state = SVC_STATE_RUNNING;
    return true;
}

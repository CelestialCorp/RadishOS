#include "service.h"

#include <abi/errors.h>
#include "radish.h"

service_t g_services[SUPERVISOR_MAX_SERVICES];
uint32_t g_service_count = 0u;

static void svc_log(const char *msg)
{
    printf("[supervisor] %s\n", msg);
}

bool svc_transition(service_t *svc, svc_state_t new_state)
{
    if (svc == 0) return false;
    svc_state_t old = svc->state;
    svc->state = new_state;
    svc_log("service transition: ");
    svc_log(svc->name);
    printf(" state=%u -> %u\n", (unsigned int)old, (unsigned int)new_state);
    return true;
}

bool svc_dependencies_satisfied(const service_t *svc)
{
    if (svc == 0) return false;
    for (uint32_t i = 0; i < svc->depends_count; ++i) {
        uint32_t dep_id = svc->depends_on[i];
        if (dep_id >= g_service_count) return false;
        if (g_services[dep_id].state != SVC_STATE_RUNNING) return false;
    }
    return true;
}

uint32_t svc_count_in_state(svc_state_t state)
{
    uint32_t count = 0u;
    for (uint32_t i = 0; i < g_service_count; ++i) {
        if (g_services[i].state == state) count++;
    }
    return count;
}

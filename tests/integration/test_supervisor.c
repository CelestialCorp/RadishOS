/* Integration test for the M6 Supervisor service lifecycle.
 *
 * Validates service registration, state transitions, dependency
 * ordering, restart policies and failure handling.
 * Runs on the host against the supervisor object files.
 */
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "supervisor.h"
#include "service.h"
#include "restart.h"

static int failures = 0;

#define CHECK(cond, name)                                              \
    do {                                                               \
        if (!(cond)) {                                                 \
            fprintf(stderr, "test-supervisor: FAIL %s\n", name);       \
            ++failures;                                                \
        } else {                                                       \
            printf("test-supervisor: PASS %s\n", name);                \
        }                                                              \
    } while (0)

int main(void)
{
    /* Reset global state. */
    g_service_count = 0u;

    /* --- registration --- */
    uint32_t id_a = supervisor_register_service("svc-a", "boot/svc-a",
                                                SVC_RESTART_NO, 0u, 0u, 0u);
    CHECK(id_a == 0u, "supervisor_register_service first service");
    CHECK(g_service_count == 1u, "service count after first register");

    uint32_t deps[1] = { id_a };
    uint32_t id_b = supervisor_register_service("svc-b", "boot/svc-b",
                                                SVC_RESTART_ON_FAILURE, 2u,
                                                deps, 1u);
    CHECK(id_b == 1u, "supervisor_register_service second service");
    CHECK(g_service_count == 2u, "service count after second register");

    /* Capacity: try to register more than SUPERVISOR_MAX_SERVICES. */
    for (uint32_t i = 2; i < SUPERVISOR_MAX_SERVICES; ++i) {
        char name[16];
        snprintf(name, sizeof(name), "svc-%u", i);
        supervisor_register_service(name, "boot/svc-x",
                                    SVC_RESTART_NO, 0u, 0u, 0u);
    }
    CHECK(g_service_count == SUPERVISOR_MAX_SERVICES, "service registry at capacity");
    uint32_t id_overflow = supervisor_register_service("svc-overflow", "boot/svc-x",
                                                       SVC_RESTART_NO, 0u, 0u, 0u);
    CHECK(id_overflow == SUPERVISOR_MAX_SERVICES, "register when full returns max");

    /* --- service_t lookups --- */
    service_t *svc_a = &g_services[0];
    CHECK(svc_a->state == SVC_STATE_NEW, "new service state is NEW");
    CHECK(strcmp(svc_a->name, "svc-a") == 0, "service name matches");
    CHECK(svc_a->restart_policy == SVC_RESTART_NO, "no restart policy");

    service_t *svc_b = &g_services[1];
    CHECK(svc_b->state == SVC_STATE_NEW, "second service state is NEW");
    CHECK(svc_b->depends_count == 1u, "dependency count");
    CHECK(svc_b->depends_on[0] == id_a, "dependency id matches");

    /* --- dependency checking --- */
    CHECK(!svc_dependencies_satisfied(svc_b), "dependencies not satisfied (a not running)");
    CHECK(svc_dependencies_satisfied(svc_a), "no dependencies satisfied trivially");

    /* --- state transitions --- */
    CHECK(svc_transition(svc_a, SVC_STATE_STARTING), "transition to STARTING");
    CHECK(svc_a->state == SVC_STATE_STARTING, "state is STARTING");
    CHECK(svc_transition(svc_a, SVC_STATE_RUNNING), "transition to RUNNING");
    CHECK(svc_a->state == SVC_STATE_RUNNING, "state is RUNNING");

    /* Now b's dependency is satisfied. */
    CHECK(svc_dependencies_satisfied(svc_b), "dependencies satisfied after a running");

    CHECK(svc_transition(svc_b, SVC_STATE_STARTING), "transition b to STARTING");
    CHECK(svc_transition(svc_b, SVC_STATE_RUNNING), "transition b to RUNNING");

    /* --- counting --- */
    CHECK(svc_count_in_state(SVC_STATE_RUNNING) == 2u, "count RUNNING = 2");
    /* The capacity fill above registered SUPERVISOR_MAX_SERVICES-2
     * filler services that are still NEW (this assertion previously
     * expected 0, which the setup itself makes impossible). */
    CHECK(svc_count_in_state(SVC_STATE_NEW) == SUPERVISOR_MAX_SERVICES - 2u,
          "count NEW = capacity fillers");

    /* --- restart policy --- */
    CHECK(!restart_should_retry(svc_a), "no restart policy: no retry");
    svc_b->state = SVC_STATE_FAILED;
    svc_b->restart_count = 0u;
    CHECK(restart_should_retry(svc_b), "on-failure policy: retry when under max");
    svc_b->restart_count = 2u;
    CHECK(!restart_should_retry(svc_b), "on-failure policy: no retry when at max");

    svc_b->restart_policy = SVC_RESTART_ALWAYS;
    svc_b->restart_count = 10u;
    CHECK(restart_should_retry(svc_b), "always policy: retry even after many attempts");

    /* --- restart service --- */
    svc_b->state = SVC_STATE_FAILED;
    svc_b->restart_count = 0u;
    svc_b->max_restart_attempts = 3u;
    CHECK(restart_service(&g_services[1]) == false, "restart_service marks FAILED (no spawn in M6)");
    CHECK(g_services[1].state == SVC_STATE_FAILED, "state stays FAILED after restart attempt");

    /* --- spawn honesty: nothing can be started yet, and the
     * supervisor must not pretend otherwise (no fake RUNNING). --- */
    g_service_count = 0u;
    uint32_t id_x = supervisor_register_service("svc-x", "boot/svc-x",
                                                SVC_RESTART_ON_FAILURE,
                                                3u, 0u, 0u);
    CHECK(id_x == 0u, "register svc-x for start attempt");
    CHECK(!supervisor_start_service(id_x),
          "start without spawn contract fails");
    CHECK(g_services[0].state == SVC_STATE_FAILED,
          "unstartable service is FAILED, not RUNNING");
    CHECK(!g_services[0].started, "failed start leaves started false");
    CHECK(g_services[0].pid == 0u, "failed start leaves pid unset");
    CHECK(svc_count_in_state(SVC_STATE_RUNNING) == 0u,
          "no service is (falsely) RUNNING");

    /* --- cleanup --- */
    g_service_count = 0u;

    if (failures == 0) {
        printf("test-supervisor: ALL PASS\n");
        return 0;
    }
    fprintf(stderr, "test-supervisor: %d failure(s)\n", failures);
    return 1;
}

#include "supervisor.h"
#include "service.h"
#include "restart.h"

#include <abi/errors.h>
#include <abi/ipc.h>
#include <abi/syscall.h>
#include "radish.h"

static void svlog(const char *msg)
{
    printf("[supervisor] %s\n", msg);
}

static void svlog_u32(const char *msg, uint32_t val)
{
    printf("[supervisor] %s: %u\n", msg, val);
}

/* Registrare un servizio. */
uint32_t supervisor_register_service(const char *name,
                                     const char *image_path,
                                     svc_restart_policy_t policy,
                                     uint32_t max_restarts,
                                     const uint32_t *depends_on,
                                     uint32_t depends_count)
{
    if (g_service_count >= SUPERVISOR_MAX_SERVICES) return SUPERVISOR_MAX_SERVICES;
    if (name == 0 || image_path == 0) return SUPERVISOR_MAX_SERVICES;
    if (depends_count > 8u) return SUPERVISOR_MAX_SERVICES;

    service_t *svc = &g_services[g_service_count];
    svc->id = g_service_count;
    svc->state = SVC_STATE_NEW;
    svc->restart_policy = policy;
    svc->max_restart_attempts = max_restarts;
    svc->restart_count = 0u;
    svc->pid = 0u;
    svc->endpoint = RADISH_HANDLE_INVALID;
    svc->started = false;
    svc->depends_count = depends_count;
    for (uint32_t i = 0; i < depends_count; ++i)
        svc->depends_on[i] = depends_on[i];

    size_t n = 0;
    while (name[n] != 0 && n < sizeof(svc->name) - 1u) {
        svc->name[n] = name[n];
        ++n;
    }
    svc->name[n] = 0;
    n = 0;
    while (image_path[n] != 0 && n < sizeof(svc->image_path) - 1u) {
        svc->image_path[n] = image_path[n];
        ++n;
    }
    svc->image_path[n] = 0;

    svlog("service registered: ");
    svlog(name);

    g_service_count++;
    return svc->id;
}

/* Avviare un singolo servizio. Per M6 (nessuna syscall di spawn),
 * il supervisor segna il servizio come RUNNING e registra
 * l'intenzione. In un'implementazione completa qui si userebbe
 * process_spawn(). */
bool supervisor_start_service(uint32_t id)
{
    if (id >= g_service_count) return false;
    service_t *svc = &g_services[id];

    if (!svc_dependencies_satisfied(svc)) {
        svlog("dependencies not satisfied for: ");
        svlog(svc->name);
        return false;
    }

    if (svc->state == SVC_STATE_RUNNING || svc->state == SVC_STATE_STARTING)
        return true;

    svc->state = SVC_STATE_STARTING;
    svlog("starting service: ");
    svlog(svc->name);

    /* Senza syscall di spawn, assumiamo che il servizio sia avviato
     * dal kernel o sia già in esecuzione. Marcio come RUNNING. */
    svc->state = SVC_STATE_RUNNING;
    svc->started = true;
    svlog("service running: ");
    svlog(svc->name);
    return true;
}

/* Avviare tutti i servizi le cui dipendenze sono soddisfatte,
 * ripetutamente finché non ci sono più servizi da avviare. */
void supervisor_start_all(void)
{
    bool progress = true;
    while (progress) {
        progress = false;
        for (uint32_t i = 0; i < g_service_count; ++i) {
            if (g_services[i].state == SVC_STATE_NEW) {
                if (supervisor_start_service(i)) progress = true;
            }
        }
    }

    /* Reportare i servizi che non possono essere avviati
     * (dipendenze mancanti). */
    for (uint32_t i = 0; i < g_service_count; ++i) {
        if (g_services[i].state == SVC_STATE_NEW) {
            svlog("service cannot start (missing deps): ");
            svlog(g_services[i].name);
            g_services[i].state = SVC_STATE_FAILED;
        }
    }
}

bool supervisor_stop_service(uint32_t id)
{
    if (id >= g_service_count) return false;
    service_t *svc = &g_services[id];
    if (svc->state == SVC_STATE_RUNNING) {
        svc->state = SVC_STATE_STOPPED;
        svlog("service stopped: ");
        svlog(svc->name);
        return true;
    }
    return false;
}

/* Loop principale del supervisor: registra i servizi noti, li avvia
 * e poi monitora i cambiamenti di stato. */
void supervisor_main(void)
{
    svlog("starting");

    /* Registrare i servizi M6 noti. */
    uint32_t devmgr_id = supervisor_register_service(
        "devmgr", "boot/devmgr", SVC_RESTART_ON_FAILURE, 3u, 0u, 0u);
    (void)devmgr_id;

    uint32_t vfs_id = supervisor_register_service(
        "vfs", "boot/vfs", SVC_RESTART_ON_FAILURE, 3u, 0u, 0u);
    (void)vfs_id;

    /* shell dipende da vfs (filesystem per eseguire comandi). */
    uint32_t deps[1] = { vfs_id };
    supervisor_register_service(
        "shell", "boot/shell", SVC_RESTART_NO, 0u, deps, 1u);

    /* Avviare tutti i servizi. */
    supervisor_start_all();

    svlog("supervisor ready, services running: ");
    svlog_u32("running", svc_count_in_state(SVC_STATE_RUNNING));

    /* Loop di monitoraggio: gestire messaggi IPC e restart. */
    radish_handle_t ep = radish_endpoint_create(0u);
    if (ep == RADISH_HANDLE_INVALID) {
        svlog("endpoint create failed");
        radish_process_exit(1);
        return;
    }

    for (;;) {
        uint8_t buf[RADISH_IPC_HEADER_SIZE + RADISH_IPC_PAYLOAD_MAX];
        radish_ipc_header_t *hdr = (radish_ipc_header_t *)buf;
        long total = radish_ipc_recv(ep, buf, sizeof(buf), 0u, 0);
        if (total < 0) {
            /* Controllare i servizi in stato FAILED per il restart. */
            for (uint32_t i = 0; i < g_service_count; ++i) {
                if (g_services[i].state == SVC_STATE_FAILED &&
                    restart_should_retry(&g_services[i])) {
                    restart_service(&g_services[i]);
                }
            }
            radish_yield();
            continue;
        }
        if ((uint32_t)total < RADISH_IPC_HEADER_SIZE) continue;

        /* Gestire messaggi di stato dai servizi. */
        uint16_t msg_type = hdr->type;
        (void)msg_type;
    }
}

int main(void)
{
    supervisor_main();
    radish_process_exit(1);
    return 1;
}

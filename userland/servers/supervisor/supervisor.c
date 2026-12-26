#include "supervisor.h"
#include "service.h"
#include "restart.h"

#include <abi/errors.h>
#include <abi/ipc.h>
#include <abi/syscall.h>
#include "radish.h"
#include <shared/protocol.h>

static void svlog(const char *msg)
{
    printf("[supervisor] %s\n", msg);
}

static void svlog_u32(const char *msg, uint32_t val)
{
    printf("[supervisor] %s: %u\n", msg, val);
}

static radish_handle_t supervisor_process_manager(void)
{
    for (radish_handle_t handle = RADISH_BOOT_HANDLE_FIRST;
         handle <= RADISH_BOOT_HANDLE(4u); ++handle) {
        radish_cap_info_t cap;
        if (radish_cap_query(handle, &cap) == RADISH_OK &&
            cap.type == RADISH_OBJECT_PROCESS_MANAGER &&
            (cap.rights & RADISH_RIGHT_SPAWN) != 0u)
            return handle;
    }
    return RADISH_HANDLE_INVALID;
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

/* Avviare un singolo servizio.
 *
 * There is currently no way for a user-space process to start another
 * process: RADISH_SYSCALL_PROCESS_SPAWN exists in the ABI numbering
 * but its contract (image source, arguments, initial capabilities)
 * is an open ADR-0020 question and the kernel handler returns
 * RADISH_ERR_UNSUPPORTED. This function therefore does NOT mark the
 * service RUNNING: no process was created, so claiming otherwise
 * would be a simulation. The service transitions STARTING -> FAILED
 * with the reason logged, and pid/started stay unset. When the spawn
 * contract is approved, this is the single place that must call it. */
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

    radish_handle_t manager = supervisor_process_manager();
    if (manager == RADISH_HANDLE_INVALID) {
        svlog("process-manager capability missing");
        svc->state = SVC_STATE_FAILED;
        return false;
    }
    radish_spawn_info_t spawn;
    spawn.image_path_pointer = (radish_u64)(uintptr_t)svc->image_path;
    spawn.image_path_length = 0u;
    for (uint64_t i = 0; i < sizeof(svc->image_path); ++i) {
        if (svc->image_path[i] == 0) {
            spawn.image_path_length = i + 1u;
            break;
        }
    }
    if (spawn.image_path_length == 0u ||
        spawn.image_path_length > 128u) {
        svc->state = SVC_STATE_FAILED;
        return false;
    }
    spawn.process_manager_handle = manager;
    spawn.reserved0 = 0u;
    spawn.reserved1 = 0u;
    spawn.reserved2 = 0u;
    spawn.reserved3 = 0u;
    long pid = radish_process_spawn(&spawn);
    if (pid <= 0) {
        svlog("process spawn failed");
        svc->state = SVC_STATE_FAILED;
        return false;
    }
    svc->pid = (uint64_t)pid;
    svc->started = true;
    svc->state = SVC_STATE_RUNNING;
    svlog_u32("service pid", (uint32_t)pid);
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

    /* Avviare tutti i servizi. With no spawn contract every service
     * ends FAILED (see supervisor_start_service); that is reported
     * verbatim instead of claiming a running system. */
    supervisor_start_all();

    svlog("supervisor ready, services running: ");
    svlog_u32("running", svc_count_in_state(SVC_STATE_RUNNING));
    svlog("services not started: process spawn unavailable");

    /* Loop di monitoraggio: polling non-blocking so the restart scan
     * below is actually reachable (a blocking recv would park here
     * forever). There is no timer/backoff syscall yet, so restart
     * attempts are paced only by radish_yield; ON_FAILURE/no-restart
     * policies terminate, ALWAYS retries keep counting. Termination
     * detection of spawned services remains impossible until a spawn
     * + exit-notification contract exists. */
    radish_handle_t ep = radish_endpoint_create(0u);
    if (ep == RADISH_HANDLE_INVALID) {
        svlog("endpoint create failed");
        radish_process_exit(1);
        return;
    }

    for (;;) {
        for (uint32_t i = 0; i < g_service_count; ++i) {
            service_t *svc = &g_services[i];
            if (svc->state != SVC_STATE_RUNNING || svc->pid == 0u)
                continue;
            radish_wait_info_t wait;
            memset(&wait, 0, sizeof(wait));
            long waited = radish_process_wait_flags(
                svc->pid, RADISH_PROCESS_WAIT_NONBLOCK, &wait);
            if (waited == RADISH_OK) {
                svlog("service terminated");
                svlog(svc->name);
                svc->state = SVC_STATE_FAILED;
                svc->started = false;
                svc->pid = 0u;
            }
        }
        uint8_t buf[RADISH_IPC_HEADER_SIZE + RADISH_IPC_PAYLOAD_MAX];
        radish_ipc_header_t *hdr = (radish_ipc_header_t *)buf;
        long total = radish_ipc_recv(ep, buf, sizeof(buf),
                                     RADISH_IPC_NONBLOCK, 0);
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

        /* Gestire messaggi di stato dai servizi. No service can send
         * any: none was spawned. Consume and ignore for now. */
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

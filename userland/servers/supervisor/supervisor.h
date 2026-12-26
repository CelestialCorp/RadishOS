#ifndef RADISHOS_SERVERS_SUPERVISOR_SUPERVISOR_H
#define RADISHOS_SERVERS_SUPERVISOR_SUPERVISOR_H

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <abi/syscall.h>
#include <abi/capability.h>

#define SVC_MAX_PATH 128u

/* Stati del ciclo di vita del servizio. */
typedef enum {
    SVC_STATE_NEW = 0,        /* registrato, non ancora avviato */
    SVC_STATE_STARTING = 1,   /* avvio in corso */
    SVC_STATE_RUNNING = 2,    /* in esecuzione */
    SVC_STATE_STOPPED = 3,    /* arrestato */
    SVC_STATE_FAILED = 4,     /* errore irreversibile */
    SVC_STATE_RESTARTING = 5, /* riavvio in corso */
} svc_state_t;

/* Politiche di restart. */
typedef enum {
    SVC_RESTART_NO = 0,       /* nessun restart */
    SVC_RESTART_ON_FAILURE = 1, /* restart solo se il servizio fallisce */
    SVC_RESTART_ALWAYS = 2,   /* restart sempre (salvo stop esplicito) */
} svc_restart_policy_t;

/* Descrittore di un servizio registrato. */
typedef struct service {
    struct service *next;
    uint32_t id;
    char name[64];
    char image_path[SVC_MAX_PATH]; /* percorso nell'initrd/VFS */
    svc_state_t state;
    svc_restart_policy_t restart_policy;
    uint32_t max_restart_attempts;
    uint32_t restart_count;
    uint64_t pid;              /* PID del processo (quando avviato) */
    radish_handle_t endpoint;  /* endpoint IPC del servizio */
    /* Dipendenze: ID dei servizi che devono essere avviati prima. */
    uint32_t depends_on[8];
    uint32_t depends_count;
    bool started;              /* true se è stato avviato almeno una volta */
} service_t;

#define SUPERVISOR_MAX_SERVICES 16u

/* Registrare un servizio. Restituisce l'ID o SUPERVISOR_MAX_SERVICES. */
uint32_t supervisor_register_service(const char *name,
                                     const char *image_path,
                                     svc_restart_policy_t policy,
                                     uint32_t max_restarts,
                                     const uint32_t *depends_on,
                                     uint32_t depends_count);

/* Avviare tutti i servizi le cui dipendenze sono soddisfatte, in ordine. */
void supervisor_start_all(void);

/* Avviare un singolo servizio per ID. */
bool supervisor_start_service(uint32_t id);

/* Arrestare un servizio. */
bool supervisor_stop_service(uint32_t id);

/* Loop principale del supervisor. */
void supervisor_main(void);

/* Entry point. */
int main(void);

#endif /* RADISHOS_SERVERS_SUPERVISOR_SUPERVISOR_H */

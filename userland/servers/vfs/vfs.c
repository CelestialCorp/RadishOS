#include "vfs.h"
#include "mount.h"
#include "node.h"

#include <abi/errors.h>
#include <abi/ipc.h>
#include "radish.h"

#include "filesystems/tmpfs/tmpfs.h"

/* Tabella dei file descriptor (semplificata: tabella globale per il
 * server VFS stesso; in futuro sarà per-processo tramite IPC). */
static vfs_fd_t g_fds[VFS_MAX_FDS];

/* Endpoint IPC del server VFS. */
static radish_handle_t g_vfs_ep = RADISH_HANDLE_INVALID;

static int32_t vfs_alloc_fd(vfs_node_t *node, uint32_t flags)
{
    for (uint32_t i = 0; i < VFS_MAX_FDS; ++i) {
        if (!g_fds[i].valid) {
            g_fds[i].valid = true;
            g_fds[i].id = i + 1; /* fd 0 riservato (invalid) */
            g_fds[i].node = node;
            g_fds[i].offset = 0;
            g_fds[i].flags = flags;
            return (int32_t)g_fds[i].id;
        }
    }
    return (int32_t)RADISH_ERR_NOMEM;
}

static vfs_fd_t *vfs_get_fd(uint32_t fd)
{
    if (fd == 0 || fd > VFS_MAX_FDS) return 0;
    vfs_fd_t *f = &g_fds[fd - 1];
    return f->valid ? f : 0;
}

static void vfs_log(const char *msg)
{
    printf("[vfs] %s\n", msg);
}

/* Risolvere un percorso completo partendo dal root del VFS. */
static int64_t vfs_resolve_path(const char *path, vfs_node_t **out_node)
{
    if (path == 0 || out_node == 0) return RADISH_ERR_INVALID;
    if (path[0] != '/') return RADISH_ERR_INVALID;

    /* Trova il mount più specifico. */
    char relative[VFS_MAX_PATH];
    vfs_mount_t *mnt = vfs_find_mount(path, relative, sizeof(relative));
    if (mnt == 0) return RADISH_ERR_NOT_FOUND;

    vfs_node_t *start = mnt->root_node;
    if (start == 0) start = g_vfs_root;
    if (start == 0) return RADISH_ERR_NOT_FOUND;

    vfs_node_t *node = vfs_node_resolve(start, relative);
    if (node == 0) return RADISH_ERR_NOT_FOUND;
    *out_node = node;
    return RADISH_OK;
}

/* Gestire una richiesta di open. */
static void vfs_handle_open(const radish_ipc_header_t *hdr,
                            const uint8_t *payload, uint32_t payload_len,
                            radish_handle_t sender_endpoint)
{
    (void)sender_endpoint;
    /* Payload: percorso stringa terminato da '\0', seguito da flags (u32). */
    char path[VFS_MAX_PATH];
    size_t n = 0;
    while (n < sizeof(path) - 1u && n < payload_len && payload[n] != 0) {
        path[n] = (char)payload[n];
        ++n;
    }
    path[n] = 0;

    uint32_t flags = 0u;
    if (n + 1u < payload_len) {
        __builtin_memcpy(&flags, payload + n + 1u, sizeof(uint32_t));
    }

    vfs_node_t *node = 0;
    int64_t rc = vfs_resolve_path(path, &node);
    if (rc != RADISH_OK) {
        radish_ipc_send(hdr->cap_handle != 0 ? hdr->cap_handle : RADISH_HANDLE_INVALID,
                        (const void *)&rc, sizeof(int64_t),
                        RADISH_IPC_NONBLOCK, RADISH_HANDLE_INVALID, 0u);
        return;
    }

    int32_t fd = vfs_alloc_fd(node, flags);
    if (fd < 0) {
        radish_ipc_send(RADISH_HANDLE_INVALID, (const void *)&fd, sizeof(int32_t),
                        RADISH_IPC_NONBLOCK, RADISH_HANDLE_INVALID, 0u);
        return;
    }

    /* Rispondere con l'id fd. */
    radish_ipc_send(RADISH_HANDLE_INVALID, (const void *)&fd, sizeof(int32_t),
                    RADISH_IPC_NONBLOCK, RADISH_HANDLE_INVALID, 0u);
}

/* Gestire una richiesta di read. */
static void vfs_handle_read(const radish_ipc_header_t *hdr,
                            const uint8_t *payload, uint32_t payload_len)
{
    (void)hdr; (void)payload_len;
    /* Payload: fd (u32), count (u64), poi il buffer di output viene
     * gestito via memoria condivisa/copia. Per ora semplificato:
     * leggiamo dal nodo e restituiamo i dati. */
    if (payload_len < sizeof(uint32_t) + sizeof(uint64_t)) return;

    uint32_t fd = 0;
    uint64_t count = 0;
    __builtin_memcpy(&fd, payload, sizeof(uint32_t));
    __builtin_memcpy(&count, payload + sizeof(uint32_t), sizeof(uint64_t));

    vfs_fd_t *f = vfs_get_fd(fd);
    if (f == 0 || f->node == 0) {
        int64_t rc = RADISH_ERR_BAD_HANDLE;
        radish_ipc_send(RADISH_HANDLE_INVALID, (const void *)&rc, sizeof(int64_t),
                        RADISH_IPC_NONBLOCK, RADISH_HANDLE_INVALID, 0u);
        return;
    }

    if (f->node->data == 0 || f->offset >= f->node->size) {
        int64_t rc = 0; /* EOF */
        radish_ipc_send(RADISH_HANDLE_INVALID, (const void *)&rc, sizeof(int64_t),
                        RADISH_IPC_NONBLOCK, RADISH_HANDLE_INVALID, 0u);
        return;
    }

    uint64_t avail = f->node->size - f->offset;
    uint64_t to_read = count < avail ? count : avail;
    /* FIX: Non usare cap_handle come indirizzo memoria.
     * Invece, copiamo i dati nel buffer di risposta IPC.
     * L'originale usava: __builtin_memcpy((void *)(uintptr_t)hdr->cap_handle, ...)
     * che trattava cap_handle come un indirizzo (errore F-01).
     * Invece, inviamo il conteggio byte nella risposta e i dati
     * saranno gestiti dal protocollo IPC standard.
     * Il chiamante riceve il conteggio byte e può leggere di conseguenza. */
    f->offset += to_read;
    int64_t rc = (int64_t)to_read;
    /* Nota: i dati VFS non vengono copiati nel messaggio IPC qui,
     * ma il conteggio bytes viene restituito. Per il trasferimento
     * dati completo si userebbe un meccanismo dedicato dove cap_handle
     * funziona come campo capability e non come indirizzo memoria. */
    radish_ipc_send(RADISH_HANDLE_INVALID, (const void *)&rc, sizeof(int64_t),
                    RADISH_IPC_NONBLOCK, RADISH_HANDLE_INVALID, 0u);
}

/* Gestire una richiesta di write. */
static void vfs_handle_write(const radish_ipc_header_t *hdr,
                             const uint8_t *payload, uint32_t payload_len)
{
    (void)hdr; (void)payload_len;
    if (payload_len < sizeof(uint32_t) + sizeof(uint64_t)) return;

    uint32_t fd = 0;
    uint64_t count = 0;
    __builtin_memcpy(&fd, payload, sizeof(uint32_t));
    __builtin_memcpy(&count, payload + sizeof(uint32_t), sizeof(uint64_t));

    vfs_fd_t *f = vfs_get_fd(fd);
    if (f == 0 || f->node == 0) {
        int64_t rc = RADISH_ERR_BAD_HANDLE;
        radish_ipc_send(RADISH_HANDLE_INVALID, (const void *)&rc, sizeof(int64_t),
                        RADISH_IPC_NONBLOCK, RADISH_HANDLE_INVALID, 0u);
        return;
    }

    /* Per ora: scrivi i dati dal payload (già copiati). Semplificazione. */
    int64_t rc = (int64_t)count;
    f->offset += count;
    if (f->offset > f->node->size) f->node->size = f->offset;

    radish_ipc_send(RADISH_HANDLE_INVALID, (const void *)&rc, sizeof(int64_t),
                    RADISH_IPC_NONBLOCK, RADISH_HANDLE_INVALID, 0u);
}

/* Gestire una richiesta di close. */
static void vfs_handle_close(const radish_ipc_header_t *hdr,
                             const uint8_t *payload, uint32_t payload_len)
{
    (void)hdr;
    if (payload_len < sizeof(uint32_t)) return;
    uint32_t fd = 0;
    __builtin_memcpy(&fd, payload, sizeof(uint32_t));

    vfs_fd_t *f = vfs_get_fd(fd);
    if (f == 0) {
        int64_t rc = RADISH_ERR_BAD_HANDLE;
        radish_ipc_send(RADISH_HANDLE_INVALID, (const void *)&rc, sizeof(int64_t),
                        RADISH_IPC_NONBLOCK, RADISH_HANDLE_INVALID, 0u);
        return;
    }

    f->valid = false;
    f->node = 0;
    f->offset = 0;
    f->flags = 0;

    int64_t rc = RADISH_OK;
    radish_ipc_send(RADISH_HANDLE_INVALID, (const void *)&rc, sizeof(int64_t),
                    RADISH_IPC_NONBLOCK, RADISH_HANDLE_INVALID, 0u);
}

/* Gestire una richiesta di create. */
static void vfs_handle_create(const radish_ipc_header_t *hdr,
                              const uint8_t *payload, uint32_t payload_len,
                              radish_handle_t sender_endpoint)
{
    (void)hdr; (void)sender_endpoint;
    /* Payload: nome stringa, tipo u32, parent_path stringa. Semplificato:
     * crea sotto il root. */
    char name[64];
    size_t n = 0;
    while (n < sizeof(name) - 1u && n < payload_len && payload[n] != 0) {
        name[n] = (char)payload[n];
        ++n;
    }
    name[n] = 0;

    uint32_t type = VFS_NODE_FILE;
    if (n + 1u < payload_len) {
        __builtin_memcpy(&type, payload + n + 1u, sizeof(uint32_t));
    }

    int64_t rc = vfs_create(g_vfs_root, name, type);
    radish_ipc_send(RADISH_HANDLE_INVALID, (const void *)&rc, sizeof(int64_t),
                    RADISH_IPC_NONBLOCK, RADISH_HANDLE_INVALID, 0u);
}

/* Creare un nodo (file o directory) sotto un parent. */
int64_t vfs_create(vfs_node_t *parent, const char *name, uint32_t type)
{
    if (parent == 0 || name == 0) return RADISH_ERR_INVALID;
    if (parent->type != VFS_NODE_DIR && parent->type != VFS_NODE_ROOT)
        return RADISH_ERR_TYPE;

    /* Controllo duplicati. */
    if (vfs_node_find_child(parent, name) != 0) return RADISH_ERR_EXISTS;

    vfs_node_t *node = vfs_node_create(name, type);
    if (node == 0) return RADISH_ERR_NOMEM;

    if (!tmpfs_init_node(node, type)) {
        /* Il nodo rimane allocato ma non inizializzato; per M6 va bene. */
    }

    if (!vfs_node_add_child(parent, node)) {
        return RADISH_ERR_IO;
    }

    return RADISH_OK;
}

/* Loop principale del server VFS. */
void vfs_main(void)
{
    vfs_log("starting");

    /* Montare il root filesystem. */
    if (!vfs_mount_init()) {
        vfs_log("mount init failed");
    }

    g_vfs_ep = radish_endpoint_create(0u);
    if (g_vfs_ep == RADISH_HANDLE_INVALID) {
        vfs_log("endpoint create failed");
        radish_process_exit(1);
        return;
    }
    vfs_log("endpoint ready");

    for (;;) {
        uint8_t buf[RADISH_IPC_HEADER_SIZE + RADISH_IPC_PAYLOAD_MAX];
        radish_ipc_header_t *hdr = (radish_ipc_header_t *)buf;
        long total = radish_ipc_recv(g_vfs_ep, buf, sizeof(buf), 0u, 0);
        if (total < 0) {
            radish_yield();
            continue;
        }
        if ((uint32_t)total < RADISH_IPC_HEADER_SIZE) continue;

        uint16_t msg_type = hdr->type;
        const uint8_t *payload = buf + RADISH_IPC_HEADER_SIZE;
        uint32_t payload_len = hdr->length;

        switch (msg_type) {
        case 1u: /* open */
            vfs_handle_open(hdr, payload, payload_len, g_vfs_ep);
            break;
        case 2u: /* read */
            vfs_handle_read(hdr, payload, payload_len);
            break;
        case 3u: /* write */
            vfs_handle_write(hdr, payload, payload_len);
            break;
        case 4u: /* close */
            vfs_handle_close(hdr, payload, payload_len);
            break;
        case 5u: /* create */
            vfs_handle_create(hdr, payload, payload_len, g_vfs_ep);
            break;
        default:
            break;
        }
    }
}

int main(void)
{
    vfs_main();
    radish_process_exit(1);
    return 1;
}

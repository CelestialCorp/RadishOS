#include "vfs.h"
#include "mount.h"
#include "node.h"

#include <abi/errors.h>
#include <abi/ipc.h>
#include "radish.h"

#include "filesystems/tmpfs/tmpfs.h"

/* File-descriptor storage. FDs are server-side objects, but every
 * entry records the authenticated owner PID (obtained by the kernel
 * through IPC_RECV's sender_pid output, ADR 0020) and every operation
 * revalidates it. Cleanup of a client's FDs when the client process
 * terminates without close is NOT implemented: there is no process
 * termination notification contract yet (ADR 0020, open questions). */
static vfs_fd_t g_fds[VFS_MAX_FDS];

/* Endpoint IPC del server VFS. */
static radish_handle_t g_vfs_ep = RADISH_HANDLE_INVALID;

static int32_t vfs_alloc_fd(vfs_node_t *node, uint32_t flags,
                            radish_u64 owner_pid)
{
    for (uint32_t i = 0; i < VFS_MAX_FDS; ++i) {
        if (!g_fds[i].valid) {
            g_fds[i].valid = true;
            g_fds[i].id = i + 1; /* fd 0 riservato (invalid) */
            g_fds[i].owner_pid = owner_pid;
            g_fds[i].node = node;
            g_fds[i].offset = 0;
            g_fds[i].flags = flags;
            g_fds[i].writable = (flags & VFS_OPEN_WRITE) != 0u;
            return (int32_t)g_fds[i].id;
        }
    }
    return (int32_t)RADISH_ERR_NOMEM;
}

/* Resolve an fd only for its owner. A foreign PID sees the fd as
 * nonexistent: existence of another process's fd is not leaked. */
static vfs_fd_t *vfs_get_fd(uint32_t fd, radish_u64 owner_pid)
{
    if (owner_pid == 0u || fd == 0 || fd > VFS_MAX_FDS) return 0;
    vfs_fd_t *f = &g_fds[fd - 1];
    if (!f->valid || f->owner_pid != owner_pid) return 0;
    return f;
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

/* Mount that would serve `path` (longest-prefix), or NULL. Used to
 * enforce read-only mounts before allocating/writing anything. */
static vfs_mount_t *vfs_mount_for_path(const char *path)
{
    char relative[VFS_MAX_PATH];
    return vfs_find_mount(path, relative, sizeof(relative));
}

/* --- core fd operations (also exercised by host tests) ------------- */

int64_t vfs_open(vfs_node_t *node, uint32_t flags, radish_u64 owner_pid)
{
    if (node == 0 || owner_pid == 0u) return RADISH_ERR_INVALID;
    if (flags == 0u || (flags & ~VFS_OPEN_FLAGS_MASK) != 0u)
        return RADISH_ERR_INVALID;
    if (node->type != VFS_NODE_FILE && node->type != VFS_NODE_DIR &&
        node->type != VFS_NODE_ROOT)
        return RADISH_ERR_TYPE;
    int32_t fd = vfs_alloc_fd(node, flags, owner_pid);
    if (fd < 0) return (int64_t)fd;
    return (int64_t)fd;
}

int64_t vfs_read(uint32_t fd, radish_u64 owner_pid, void *buf, uint64_t count)
{
    if (count > 0u && buf == 0) return RADISH_ERR_INVALID;
    vfs_fd_t *f = vfs_get_fd(fd, owner_pid);
    if (f == 0 || f->node == 0) return RADISH_ERR_BAD_HANDLE;
    if (f->node->type != VFS_NODE_FILE) return RADISH_ERR_TYPE;
    if (count == 0u) return 0;
    if (f->offset >= f->node->size) return 0; /* EOF */

    uint64_t avail = f->node->size - f->offset;
    uint64_t to_read = count < avail ? count : avail;
    if (to_read > 0u && f->node->data == 0) return RADISH_ERR_IO;
    __builtin_memcpy(buf, f->node->data + f->offset, (size_t)to_read);
    f->offset += to_read;
    return (int64_t)to_read;
}

int64_t vfs_write(uint32_t fd, radish_u64 owner_pid,
                  const void *buf, uint64_t count)
{
    if (count > 0u && buf == 0) return RADISH_ERR_INVALID;
    vfs_fd_t *f = vfs_get_fd(fd, owner_pid);
    if (f == 0 || f->node == 0) return RADISH_ERR_BAD_HANDLE;
    if (f->node->type != VFS_NODE_FILE) return RADISH_ERR_TYPE;
    if (!f->writable) return RADISH_ERR_DENIED;
    if (count == 0u) return 0;
    if (count > UINT64_MAX - f->offset) return RADISH_ERR_RANGE;

    uint64_t end = f->offset + count;
    if (end > f->node->data_capacity &&
        !tmpfs_grow_data(f->node, end))
        return RADISH_ERR_NOMEM;
    /* Zero any gap between the previous EOF and this write so stale
     * pool bytes are never exposed as file content. */
    if (f->offset > f->node->size)
        __builtin_memset(f->node->data + f->node->size, 0,
                         (size_t)(f->offset - f->node->size));
    __builtin_memcpy(f->node->data + f->offset, buf, (size_t)count);
    f->offset = end;
    if (end > f->node->size) f->node->size = end;
    return (int64_t)count;
}

int64_t vfs_close(uint32_t fd, radish_u64 owner_pid)
{
    vfs_fd_t *f = vfs_get_fd(fd, owner_pid);
    if (f == 0) return RADISH_ERR_BAD_HANDLE;
    f->valid = false;
    f->node = 0;
    f->owner_pid = 0u;
    f->offset = 0;
    f->flags = 0;
    f->writable = false;
    return RADISH_OK;
}

/* Creare un nodo (file o directory) sotto un parent. */
int64_t vfs_create(vfs_node_t *parent, const char *name, uint32_t type)
{
    if (parent == 0 || name == 0 || name[0] == '\0') return RADISH_ERR_INVALID;
    if (type != VFS_NODE_FILE && type != VFS_NODE_DIR) return RADISH_ERR_TYPE;
    if (parent->type != VFS_NODE_DIR && parent->type != VFS_NODE_ROOT)
        return RADISH_ERR_TYPE;
    for (const char *p = name; *p != '\0'; ++p) {
        if (*p == '/') return RADISH_ERR_INVALID;
    }

    /* Controllo duplicati. */
    if (vfs_node_find_child(parent, name) != 0) return RADISH_ERR_EXISTS;

    vfs_node_t *node = vfs_node_create(name, type);
    if (node == 0) return RADISH_ERR_NOMEM;

    if (!tmpfs_init_node(node, type)) return RADISH_ERR_IO;

    if (!vfs_node_add_child(parent, node)) return RADISH_ERR_IO;

    return RADISH_OK;
}

/* --- IPC reply path (ADR 0020) -------------------------------------- */

/* Send the single protocol reply for `hdr`: one contiguous
 * header+payload message through the SEND-only reply capability the
 * client transferred in hdr->cap_handle, then close that received
 * handle (one-response protocol rule). `cap_handle` is an opaque
 * process-local handle, never a memory address. Requests without a
 * transferred reply capability (or with insufficient rights) cannot
 * be answered and are dropped. */
static void vfs_reply(const radish_ipc_header_t *hdr,
                      const uint8_t *payload, uint32_t payload_len)
{
    radish_handle_t reply_ep = hdr->cap_handle;
    if (reply_ep == RADISH_HANDLE_INVALID) return;
    if (payload_len > RADISH_IPC_PAYLOAD_MAX) payload_len = RADISH_IPC_PAYLOAD_MAX;

    radish_cap_info_t info;
    if (radish_cap_query(reply_ep, &info) != RADISH_OK ||
        info.type != RADISH_OBJECT_ENDPOINT ||
        (info.rights & RADISH_RIGHT_SEND) == 0u) {
        (void)radish_handle_close(reply_ep);
        return;
    }

    uint8_t message[RADISH_IPC_HEADER_SIZE + RADISH_IPC_PAYLOAD_MAX];
    radish_ipc_header_t reply_header;
    reply_header.version = RADISH_IPC_VERSION;
    reply_header.type = hdr->type;
    reply_header.length = payload_len;
    reply_header.request_id = hdr->request_id;
    reply_header.cap_handle = 0u;
    reply_header.flags = 0u;
    __builtin_memcpy(message, &reply_header, RADISH_IPC_HEADER_SIZE);
    if (payload_len > 0u && payload != 0)
        __builtin_memcpy(message + RADISH_IPC_HEADER_SIZE, payload,
                         payload_len);

    (void)radish_ipc_send(reply_ep, message,
                          RADISH_IPC_HEADER_SIZE + payload_len,
                          RADISH_IPC_NONBLOCK, RADISH_HANDLE_INVALID, 0u);
    (void)radish_handle_close(reply_ep);
}

static void vfs_reply_status(const radish_ipc_header_t *hdr, int64_t status)
{
    vfs_reply(hdr, (const uint8_t *)&status, sizeof(status));
}

/* Gestire una richiesta di open.
 * Payload: percorso stringa terminato da '\0', seguito da flags u32. */
static void vfs_handle_open(const radish_ipc_header_t *hdr,
                            const uint8_t *payload, uint32_t payload_len,
                            radish_u64 sender_pid)
{
    char path[VFS_MAX_PATH];
    size_t n = 0;
    while (n < payload_len && payload[n] != 0) {
        if (n >= sizeof(path) - 1u) {
            vfs_reply_status(hdr, RADISH_ERR_TOO_BIG);
            return;
        }
        path[n] = (char)payload[n];
        ++n;
    }
    if (n >= payload_len) { /* no NUL terminator inside the payload */
        vfs_reply_status(hdr, RADISH_ERR_INVALID);
        return;
    }
    path[n] = 0;
    if (payload_len < n + 1u + sizeof(uint32_t)) {
        vfs_reply_status(hdr, RADISH_ERR_INVALID);
        return;
    }
    uint32_t flags = 0u;
    __builtin_memcpy(&flags, payload + n + 1u, sizeof(uint32_t));

    if ((flags & VFS_OPEN_WRITE) != 0u) {
        vfs_mount_t *mnt = vfs_mount_for_path(path);
        if (mnt != 0 && mnt->read_only) {
            vfs_reply_status(hdr, RADISH_ERR_DENIED);
            return;
        }
    }

    vfs_node_t *node = 0;
    int64_t rc = vfs_resolve_path(path, &node);
    if (rc != RADISH_OK) {
        vfs_reply_status(hdr, rc);
        return;
    }
    rc = vfs_open(node, flags, sender_pid);
    vfs_reply_status(hdr, rc);
}

/* Gestire una richiesta di read.
 * Payload: fd (u32), count (u64). Reply payload: the bytes read
 * (hdr.length == byte count, clamped to one IPC payload). */
static void vfs_handle_read(const radish_ipc_header_t *hdr,
                            const uint8_t *payload, uint32_t payload_len,
                            radish_u64 sender_pid)
{
    if (payload_len < sizeof(uint32_t) + sizeof(uint64_t)) {
        vfs_reply_status(hdr, RADISH_ERR_INVALID);
        return;
    }
    uint32_t fd = 0;
    uint64_t count = 0;
    __builtin_memcpy(&fd, payload, sizeof(uint32_t));
    __builtin_memcpy(&count, payload + sizeof(uint32_t), sizeof(uint64_t));
    if (count > RADISH_IPC_PAYLOAD_MAX) count = RADISH_IPC_PAYLOAD_MAX;

    uint8_t buffer[RADISH_IPC_PAYLOAD_MAX];
    int64_t rc = vfs_read(fd, sender_pid, buffer, count);
    if (rc < 0) {
        vfs_reply_status(hdr, rc);
        return;
    }
    vfs_reply(hdr, buffer, (uint32_t)rc);
}

/* Gestire una richiesta di write.
 * Payload: fd (u32), count (u64), poi `count` byte di dati inline. */
static void vfs_handle_write(const radish_ipc_header_t *hdr,
                             const uint8_t *payload, uint32_t payload_len,
                             radish_u64 sender_pid)
{
    if (payload_len < sizeof(uint32_t) + sizeof(uint64_t)) {
        vfs_reply_status(hdr, RADISH_ERR_INVALID);
        return;
    }
    uint32_t fd = 0;
    uint64_t count = 0;
    __builtin_memcpy(&fd, payload, sizeof(uint32_t));
    __builtin_memcpy(&count, payload + sizeof(uint32_t), sizeof(uint64_t));
    if (count > payload_len - (sizeof(uint32_t) + sizeof(uint64_t))) {
        vfs_reply_status(hdr, RADISH_ERR_INVALID);
        return;
    }
    const uint8_t *data = payload + sizeof(uint32_t) + sizeof(uint64_t);
    int64_t rc = vfs_write(fd, sender_pid, data, count);
    vfs_reply_status(hdr, rc);
}

/* Gestire una richiesta di close. Payload: fd (u32). */
static void vfs_handle_close(const radish_ipc_header_t *hdr,
                             const uint8_t *payload, uint32_t payload_len,
                             radish_u64 sender_pid)
{
    if (payload_len < sizeof(uint32_t)) {
        vfs_reply_status(hdr, RADISH_ERR_INVALID);
        return;
    }
    uint32_t fd = 0;
    __builtin_memcpy(&fd, payload, sizeof(uint32_t));
    vfs_reply_status(hdr, vfs_close(fd, sender_pid));
}

/* Gestire una richiesta di create.
 * Payload: nome '\0', tipo u32, parent_path '\0' (opzionale; assente o
 * vuoto = root). Il mount del parent deve essere scrivibile. */
static void vfs_handle_create(const radish_ipc_header_t *hdr,
                              const uint8_t *payload, uint32_t payload_len,
                              radish_u64 sender_pid)
{
    (void)sender_pid;
    char name[64];
    size_t n = 0;
    while (n < payload_len && payload[n] != 0) {
        if (n >= sizeof(name) - 1u) {
            vfs_reply_status(hdr, RADISH_ERR_TOO_BIG);
            return;
        }
        name[n] = (char)payload[n];
        ++n;
    }
    if (n >= payload_len || payload_len < n + 1u + sizeof(uint32_t)) {
        vfs_reply_status(hdr, RADISH_ERR_INVALID);
        return;
    }
    name[n] = 0;

    uint32_t type = 0u;
    __builtin_memcpy(&type, payload + n + 1u, sizeof(uint32_t));

    vfs_node_t *parent = g_vfs_root;
    const char *parent_path = "/";
    char parent_buffer[VFS_MAX_PATH];
    size_t rest = n + 1u + sizeof(uint32_t);
    if (rest < payload_len && payload[rest] != 0) {
        size_t m = 0;
        while (rest + m < payload_len && payload[rest + m] != 0) {
            if (m >= sizeof(parent_buffer) - 1u) {
                vfs_reply_status(hdr, RADISH_ERR_TOO_BIG);
                return;
            }
            parent_buffer[m] = (char)payload[rest + m];
            ++m;
        }
        if (rest + m >= payload_len) {
            vfs_reply_status(hdr, RADISH_ERR_INVALID);
            return;
        }
        parent_buffer[m] = 0;
        parent_path = parent_buffer;
        int64_t rc = vfs_resolve_path(parent_path, &parent);
        if (rc != RADISH_OK) {
            vfs_reply_status(hdr, rc);
            return;
        }
    }

    vfs_mount_t *mnt = vfs_mount_for_path(parent_path);
    if (mnt != 0 && mnt->read_only) {
        vfs_reply_status(hdr, RADISH_ERR_DENIED);
        return;
    }
    vfs_reply_status(hdr, vfs_create(parent, name, type));
}

/* Loop principale del server VFS. */
void vfs_main(void)
{
    vfs_log("starting");

    if (!vfs_init()) {
        vfs_log("vfs_init failed");
        radish_process_exit(1);
        return;
    }
    if (!vfs_mount_init()) {
        vfs_log("mount init failed");
        radish_process_exit(1);
        return;
    }

    /* Root namespace (read-only in this M6 server: the initrd is not
     * exposed as VFS nodes yet) plus a writable tmpfs at /tmp. */
    if (!vfs_mount("/", g_vfs_root, 1u, true)) {
        vfs_log("root mount failed");
        radish_process_exit(1);
        return;
    }
    if (vfs_create(g_vfs_root, "tmp", VFS_NODE_DIR) == RADISH_OK) {
        vfs_node_t *tmp_dir = vfs_node_find_child(g_vfs_root, "tmp");
        if (tmp_dir == 0 || !vfs_mount("/tmp", tmp_dir, 0u, false))
            vfs_log("tmpfs mount failed (root only)");
    } else {
        vfs_log("tmp dir create failed (root only)");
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
        radish_u64 sender_pid = 0u;
        long total = radish_ipc_recv_from(g_vfs_ep, buf, sizeof(buf), 0u,
                                          &sender_pid);
        if (total < 0) {
            radish_yield();
            continue;
        }
        if ((uint32_t)total < RADISH_IPC_HEADER_SIZE) continue;
        if (hdr->version != RADISH_IPC_VERSION ||
            hdr->length > RADISH_IPC_PAYLOAD_MAX ||
            (uint32_t)total != RADISH_IPC_HEADER_SIZE + hdr->length)
            continue;
        if (sender_pid == 0u) continue; /* kernel always sets it; be safe */

        uint16_t msg_type = hdr->type;
        const uint8_t *payload = buf + RADISH_IPC_HEADER_SIZE;
        uint32_t payload_len = hdr->length;

        switch (msg_type) {
        case VFS_MSG_OPEN:
            vfs_handle_open(hdr, payload, payload_len, sender_pid);
            break;
        case VFS_MSG_READ:
            vfs_handle_read(hdr, payload, payload_len, sender_pid);
            break;
        case VFS_MSG_WRITE:
            vfs_handle_write(hdr, payload, payload_len, sender_pid);
            break;
        case VFS_MSG_CLOSE:
            vfs_handle_close(hdr, payload, payload_len, sender_pid);
            break;
        case VFS_MSG_CREATE:
            vfs_handle_create(hdr, payload, payload_len, sender_pid);
            break;
        default:
            vfs_reply_status(hdr, RADISH_ERR_INVALID);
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

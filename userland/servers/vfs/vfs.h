#ifndef RADISHOS_SERVERS_VFS_VFS_H
#define RADISHOS_SERVERS_VFS_VFS_H

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <abi/syscall.h>
#include <abi/capability.h>

/* VFS node types. */
#define VFS_NODE_ROOT 0u
#define VFS_NODE_DIR 1u
#define VFS_NODE_FILE 2u

/* VFS node: represents a file or directory in the namespace. */
typedef struct vfs_node {
    struct vfs_node *parent;
    struct vfs_node *first_child;
    struct vfs_node *next_sibling;
    char name[64];
    uint32_t type;          /* VFS_NODE_* */
    uint32_t flags;         /* permissions, etc. */
    uint64_t size;          /* file size in bytes */
    uint8_t *data;          /* file data (for tmpfs files) */
    uint64_t data_capacity; /* allocated data capacity */
    void *fs_private;       /* filesystem-specific data (tmpfs, initrd) */
} vfs_node_t;

/* File descriptor: server-side reference to an open file. FD ids are
 * only meaningful together with the authenticated owner PID recorded
 * here (kernel-provided via IPC_RECV R8, ADR 0020): another process
 * presenting the same numeric fd is rejected as if it did not exist. */
typedef struct vfs_fd {
    uint32_t id;            /* fd number (1-based; 0 is invalid) */
    radish_u64 owner_pid;   /* authenticated PID of the opening process */
    vfs_node_t *node;       /* referenced node (not owned) */
    uint64_t offset;        /* read/write offset */
    uint32_t flags;         /* open flags (VFS_OPEN_* below) */
    bool writable;          /* flags contained VFS_OPEN_WRITE at open */
    bool valid;
} vfs_fd_t;

/* Open flags (server protocol, not a kernel ABI). */
#define VFS_OPEN_READ 0x1u
#define VFS_OPEN_WRITE 0x2u
#define VFS_OPEN_FLAGS_MASK (VFS_OPEN_READ | VFS_OPEN_WRITE)

/* IPC message types handled by the VFS server loop. Requests and the
 * single reply share the same type field; the reply is sent with one
 * radish_ipc_send of header+payload through the SEND-only reply
 * capability transferred in hdr->cap_handle (ADR 0020). */
#define VFS_MSG_OPEN 1u
#define VFS_MSG_READ 2u
#define VFS_MSG_WRITE 3u
#define VFS_MSG_CLOSE 4u
#define VFS_MSG_CREATE 5u

/* Maximum open file descriptors (server-wide storage; ownership is
 * per-process via owner_pid). */
#define VFS_MAX_FDS 64u
#define VFS_MAX_PATH 256u
#define VFS_MAX_NODES 256u

/* VFS root node (the namespace root). */
extern vfs_node_t *g_vfs_root;

/* Mount point: associates a path prefix with a filesystem. */
typedef struct vfs_mount {
    struct vfs_mount *next;
    char mount_point[VFS_MAX_PATH]; /* e.g. "/", "/tmp" */
    vfs_node_t *root_node;          /* root node of the mounted fs */
    uint32_t fs_type;               /* 0=tmpfs, 1=initrd (read-only) */
    bool read_only;
} vfs_mount_t;

/* Inizializzare il VFS: creare il nodo root e montare initrd come root. */
bool vfs_init(void);

/* Risolvere un percorso verso un nodo. `out_node` viene impostato al
 * nodo trovato. Restituisce RADISH_OK o un codice errore. */
int64_t vfs_lookup(const char *path, vfs_node_t **out_node);

/* Aprire un nodo e allocare un file descriptor per `owner_pid`.
 * Restituisce l'id fd (>= 1) o un codice errore negativo. */
int64_t vfs_open(vfs_node_t *node, uint32_t flags, radish_u64 owner_pid);

/* Leggere da un fd di `owner_pid`, copiando i dati in `buf`.
 * Restituisce i byte letti (0 a EOF) o un codice errore negativo. */
int64_t vfs_read(uint32_t fd, radish_u64 owner_pid, void *buf, uint64_t count);

/* Scrivere su un fd scrivibile di `owner_pid`, copiando i dati da
 * `buf` nel file. Restituisce i byte scritti o un errore negativo. */
int64_t vfs_write(uint32_t fd, radish_u64 owner_pid,
                  const void *buf, uint64_t count);

/* Chiudere un fd di `owner_pid`. Restituisce RADISH_OK o un errore. */
int64_t vfs_close(uint32_t fd, radish_u64 owner_pid);

/* Creare un nodo (file o directory) sotto un parent. */
int64_t vfs_create(vfs_node_t *parent, const char *name, uint32_t type);

/* Loop principale del server VFS (riceve richieste IPC da client). */
void vfs_main(void);

/* Entry point. */
int main(void);

#endif /* RADISHOS_SERVERS_VFS_VFS_H */

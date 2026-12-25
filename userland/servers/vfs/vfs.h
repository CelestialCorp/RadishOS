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

/* File descriptor: capability-like reference to an open file. */
typedef struct vfs_fd {
    uint32_t id;            /* fd number within the process */
    vfs_node_t *node;       /* referenced node (not owned) */
    uint64_t offset;        /* read/write offset */
    uint32_t flags;         /* open flags (read/write) */
    bool valid;
} vfs_fd_t;

/* Maximum open file descriptors per process (simplified: global table). */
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

/* Aprire un nodo e allocare un file descriptor. Restituisce l'id fd o
 * un codice errore negativo. */
int64_t vfs_open(vfs_node_t *node, uint32_t flags);

/* Leggere da un fd. Restituisce i byte letti o un codice errore. */
int64_t vfs_read(uint32_t fd, void *buf, uint64_t count);

/* Scrivere su un fd. Restituisce i byte scritti o un codice errore. */
int64_t vfs_write(uint32_t fd, const void *buf, uint64_t count);

/* Chiudere un fd. Restituisce RADISH_OK o un codice errore. */
int64_t vfs_close(uint32_t fd);

/* Creare un nodo (file o directory) sotto un parent. */
int64_t vfs_create(vfs_node_t *parent, const char *name, uint32_t type);

/* Loop principale del server VFS (riceve richieste IPC da client). */
void vfs_main(void);

/* Entry point. */
int main(void);

#endif /* RADISHOS_SERVERS_VFS_VFS_H */

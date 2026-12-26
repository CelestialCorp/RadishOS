#ifndef RADISHOS_SERVERS_VFS_MOUNT_H
#define RADISHOS_SERVERS_VFS_MOUNT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "vfs.h"

/* Inizializzare la tabella di mount e montare initrd come root. */
bool vfs_mount_init(void);

/* Montare un filesystem su un mount point. */
bool vfs_mount(const char *mount_point, vfs_node_t *root_node,
               uint32_t fs_type, bool read_only);

/* Smontare un mount point. */
bool vfs_unmount(const char *mount_point);

/* Trovare il mount più specifico che contiene il percorso. Restituisce
 * il mount e il percorso relativo all'interno del mount. */
vfs_mount_t *vfs_find_mount(const char *path, char *relative_path,
                            size_t relative_path_size);

/* Elencare tutti i mount (diagnostica). */
void vfs_mount_list(void);

#endif /* RADISHOS_SERVERS_VFS_MOUNT_H */

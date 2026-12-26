#ifndef RADISHOS_SERVERS_VFS_NODE_H
#define RADISHOS_SERVERS_VFS_NODE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "vfs.h"

/* Creare un nuovo nodo. Il chiamante diventa proprietario. */
vfs_node_t *vfs_node_create(const char *name, uint32_t type);

/* Rilasciare un nodo (e tutti i figli se è una directory). */
void vfs_node_release(vfs_node_t *node);

/* Aggiungere un figlio a una directory. */
bool vfs_node_add_child(vfs_node_t *parent, vfs_node_t *child);

/* Rimuovere un figlio da una directory. */
bool vfs_node_remove_child(vfs_node_t *parent, vfs_node_t *child);

/* Trovare un figlio per nome. */
vfs_node_t *vfs_node_find_child(vfs_node_t *dir, const char *name);

/* Risolvere un percorso relativo dentro una directory. */
vfs_node_t *vfs_node_resolve(vfs_node_t *dir, const char *path);

/* Ottenere il nodo root del VFS. */
vfs_node_t *vfs_root_node(void);

#endif /* RADISHOS_SERVERS_VFS_NODE_H */

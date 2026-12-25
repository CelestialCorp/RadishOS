#ifndef RADISHOS_FILESYSTEMS_TMPFS_TMPFS_H
#define RADISHOS_FILESYSTEMS_TMPFS_TMPFS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "vfs/vfs.h"

/* Inizializzare un nodo come directory o file tmpfs. Il nodo deve
 * già esistere (creato da vfs_node_create). */
bool tmpfs_init_node(vfs_node_t *node, uint32_t type);

/* Allocare/espandere i dati di un file tmpfs. */
bool tmpfs_grow_data(vfs_node_t *node, uint64_t new_size);

/* Liberare i dati di un nodo tmpfs. */
void tmpfs_free_node(vfs_node_t *node);

/* Numero massimo di byte allocabili da tmpfs (semplificato: limite statico). */
#define TMPFS_MAX_BYTES (1u * 1024u * 1024u) /* 1 MiB */
extern uint64_t g_tmpfs_used_bytes;

#endif /* RADISHOS_FILESYSTEMS_TMPFS_TMPFS_H */

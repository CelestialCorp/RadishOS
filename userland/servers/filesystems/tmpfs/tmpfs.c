#include "tmpfs.h"

#include <abi/errors.h>
#include "radish.h"

uint64_t g_tmpfs_used_bytes = 0u;

static uint8_t *tmpfs_alloc_bytes(uint64_t size)
{
    if (size == 0u || size > TMPFS_MAX_BYTES) return 0;
    if (g_tmpfs_used_bytes + size > TMPFS_MAX_BYTES) return 0;
    /* Per semplicità M6: usiamo un allocatore lineare statico.
     * I blocchi non vengono mai liberati singolarmente; l'intero
     * tmpfs viene resettato solo allo smontaggio. */
    static uint8_t tmpfs_pool[TMPFS_MAX_BYTES];
    static uint64_t pool_offset = 0u;
    uint8_t *ptr = tmpfs_pool + pool_offset;
    pool_offset += size;
    g_tmpfs_used_bytes += size;
    return ptr;
}

bool tmpfs_init_node(vfs_node_t *node, uint32_t type)
{
    if (node == 0) return false;
    if (type == VFS_NODE_DIR) {
        node->data = 0;
        node->data_capacity = 0u;
        node->size = 0u;
        return true;
    }
    if (type == VFS_NODE_FILE) {
        node->data = 0;
        node->data_capacity = 0u;
        node->size = 0u;
        return true;
    }
    return false;
}

bool tmpfs_grow_data(vfs_node_t *node, uint64_t new_size)
{
    if (node == 0) return false;
    if (new_size <= node->data_capacity) return true;
    /* Alloca un nuovo blocco e copia i dati esistenti. */
    uint8_t *new_data = tmpfs_alloc_bytes(new_size);
    if (new_data == 0) return false;
    if (node->data != 0 && node->size > 0u) {
        __builtin_memcpy(new_data, node->data, node->size);
    }
    node->data = new_data;
    node->data_capacity = new_size;
    return true;
}

void tmpfs_free_node(vfs_node_t *node)
{
    if (node == 0) return;
    /* Nota: i blocchi del pool non vengono singolarmente liberati;
     * vengono rilasciati solo allo smontaggio dell'intero tmpfs.
     * Questo è accettabile per M6 (nessun hotplug/unmount frequente). */
    node->data = 0;
    node->data_capacity = 0u;
    node->size = 0u;
}

#include "node.h"
#include "vfs/vfs.h"

#include <abi/errors.h>
#include "radish.h"

static vfs_node_t g_nodes[VFS_MAX_NODES];
static uint32_t g_node_count = 0u;
vfs_node_t *g_vfs_root = 0;

vfs_node_t *vfs_node_create(const char *name, uint32_t type)
{
    if (name == 0 || g_node_count >= VFS_MAX_NODES) return 0;
    vfs_node_t *node = &g_nodes[g_node_count++];
    memset(node, 0, sizeof(*node));
    size_t n = 0;
    while (name[n] != 0 && n < sizeof(node->name) - 1u) {
        node->name[n] = name[n];
        ++n;
    }
    node->name[n] = 0;
    node->type = type;
    node->parent = 0;
    node->first_child = 0;
    node->next_sibling = 0;
    node->flags = 0u;
    node->size = 0u;
    node->data = 0;
    node->data_capacity = 0u;
    node->fs_private = 0;
    return node;
}

void vfs_node_release(vfs_node_t *node)
{
    if (node == 0) return;
    if (node->type == VFS_NODE_DIR) {
        /* Rilascia ricorsivamente tutti i figli. */
        vfs_node_t *child = node->first_child;
        while (child != 0) {
            vfs_node_t *next = child->next_sibling;
            vfs_node_release(child);
            child = next;
        }
        node->first_child = 0;
    }
    if (node->data != 0) {
        /* Per semplicità, i dati tmpfs vengono rilasciati dal filesystem. */
        node->data = 0;
        node->data_capacity = 0u;
    }
    node->type = 0u; /* marca come libero */
}

bool vfs_node_add_child(vfs_node_t *parent, vfs_node_t *child)
{
    if (parent == 0 || child == 0) return false;
    if (parent->type != VFS_NODE_DIR && parent->type != VFS_NODE_ROOT)
        return false;
    child->parent = parent;
    child->next_sibling = parent->first_child;
    parent->first_child = child;
    return true;
}

bool vfs_node_remove_child(vfs_node_t *parent, vfs_node_t *child)
{
    if (parent == 0 || child == 0) return false;
    if (parent->first_child == child) {
        parent->first_child = child->next_sibling;
        child->parent = 0;
        child->next_sibling = 0;
        return true;
    }
    vfs_node_t *cur = parent->first_child;
    while (cur != 0 && cur->next_sibling != child)
        cur = cur->next_sibling;
    if (cur == 0) return false;
    cur->next_sibling = child->next_sibling;
    child->parent = 0;
    child->next_sibling = 0;
    return true;
}

vfs_node_t *vfs_node_find_child(vfs_node_t *dir, const char *name)
{
    if (dir == 0 || name == 0) return 0;
    vfs_node_t *child = dir->first_child;
    while (child != 0) {
        if (strcmp(child->name, name) == 0) return child;
        child = child->next_sibling;
    }
    return 0;
}

vfs_node_t *vfs_node_resolve(vfs_node_t *dir, const char *path)
{
    if (path == 0) return 0;
    vfs_node_t *cur = dir;
    const char *p = path;
    while (*p != 0) {
        /* Salta gli slash iniziali. */
        while (*p == '/') p++;
        if (*p == 0) break;
        /* Estrai il prossimo componente. A component that does not fit
         * is rejected outright: silently truncating it could resolve
         * to a different node than the caller named. */
        char comp[64];
        size_t n = 0;
        while (*p != 0 && *p != '/' && n < sizeof(comp) - 1u) {
            comp[n++] = *p++;
        }
        if (*p != 0 && *p != '/') return 0;
        comp[n] = 0;
        if (strcmp(comp, "..") == 0) {
            if (cur->parent != 0) cur = cur->parent;
            continue;
        }
        if (strcmp(comp, ".") == 0) continue;
        vfs_node_t *next = vfs_node_find_child(cur, comp);
        if (next == 0) return 0;
        cur = next;
    }
    return cur;
}

vfs_node_t *vfs_root_node(void) { return g_vfs_root; }

bool vfs_init(void)
{
    g_node_count = 0u;
    g_vfs_root = vfs_node_create("/", VFS_NODE_ROOT);
    if (g_vfs_root == 0) return false;
    return true;
}

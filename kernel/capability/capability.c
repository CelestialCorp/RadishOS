#include "capability.h"
#include "mm/heap.h"
#include <abi/capability.h>

static bool rights_valid_for_type(uint32_t type, uint32_t rights)
{
    uint32_t allowed = 0;
    switch (type) {
    case RADISH_OBJECT_ENDPOINT:
        allowed = RADISH_RIGHT_SEND | RADISH_RIGHT_RECV | RADISH_RIGHT_DELEGATE;
        break;
    case RADISH_OBJECT_DEVICE:
        allowed = RADISH_RIGHT_QUERY | RADISH_RIGHT_DELEGATE;
        break;
    default:
        return false;
    }
    return rights != 0u && (rights & ~allowed) == 0u;
}

static void link_child(cap_node_t *parent, cap_node_t *child)
{
    child->parent = parent;
    child->sibling = parent->children;
    parent->children = child;
    ++parent->refs; /* parent stays alive while a child exists */
}

cap_node_t *cap_node_create_root(kernel_object_t *object, uint32_t rights)
{
    if (object == 0 || (rights & ~RADISH_RIGHT_MASK) != 0u ||
        !rights_valid_for_type(object->type, rights))
        return 0;
    if (!kernel_object_ref(object)) return 0;
    cap_node_t *node = (cap_node_t *)heap_calloc(1, sizeof(*node));
    if (node == 0) {
        (void)kernel_object_unref(object);
        return 0;
    }
    node->object = object;
    node->type = object->type;
    node->rights = rights;
    node->refs = 1u; /* the creating handle slot */
    return node;
}

cap_node_t *cap_node_derive(cap_node_t *source, uint32_t rights)
{
    if (source == 0 || source->revoked ||
        (rights & ~RADISH_RIGHT_MASK) != 0u ||
        !rights_valid_for_type(source->type, rights) ||
        rights == source->rights || (rights & ~source->rights) != 0u)
        return 0;
    if (!kernel_object_ref(source->object)) return 0;
    cap_node_t *node = (cap_node_t *)heap_calloc(1, sizeof(*node));
    if (node == 0) {
        (void)kernel_object_unref(source->object);
        return 0;
    }
    node->object = source->object;
    node->type = source->type;
    node->rights = rights;
    node->refs = 1u; /* the derived handle slot */
    link_child(source, node);
    return node;
}

static uint32_t revoke_subtree(cap_node_t *node)
{
    uint32_t count = 0;
    if (node == 0 || node->revoked) return 0;
    node->revoked = true;
    ++count;
    for (cap_node_t *child = node->children; child != 0; child = child->sibling)
        count += revoke_subtree(child);
    return count;
}

uint32_t cap_node_revoke(cap_node_t *node) { return revoke_subtree(node); }

void cap_node_unref(cap_node_t *node)
{
    if (node == 0) return;
    if (node->refs == 0u) return;
    --node->refs;
    if (node->refs != 0u) return;
    /* Unlink from the parent's child list. */
    if (node->parent != 0) {
        cap_node_t **cursor = &node->parent->children;
        while (*cursor != 0 && *cursor != node) cursor = &(*cursor)->sibling;
        if (*cursor == node) *cursor = node->sibling;
        cap_node_t *parent = node->parent;
        node->parent = 0;
        cap_node_unref(parent); /* drop the child's reference */
    }
    /* Children must be gone before the last reference disappears
     * (each child holds one reference on this node). */
    if (node->children != 0) return;
    if (node->object != 0) {
        (void)kernel_object_unref(node->object);
        node->object = 0;
    }
    (void)heap_free(node);
}

bool cap_node_rights_check(const cap_node_t *node, uint32_t required)
{
    return node != 0 && !node->revoked && (node->rights & required) == required;
}

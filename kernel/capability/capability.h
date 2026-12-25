#ifndef RADISHOS_KERNEL_CAPABILITY_CAPABILITY_H
#define RADISHOS_KERNEL_CAPABILITY_CAPABILITY_H

#include <stdbool.h>
#include <stdint.h>
#include "object.h"

/* Capability node (ADR 0004). A node is the kernel representation of
 * one typed authority: it references a kernel object, carries an
 * explicit rights mask and, when derived, an explicit parent.
 * Revocation marks a node and its whole descendant subtree; revoked
 * nodes can never become valid again. Rights are validated according
 * to RADISH_OBJECT_*; SPAWN and SEND share bit 0x1 in the ABI and
 * their meaning is selected by the capability object type. */

typedef struct cap_node {
    kernel_object_t *object;
    uint32_t type;   /* RADISH_OBJECT_* mirrored from the object */
    uint32_t rights; /* subset of parent rights for derived nodes */
    bool revoked;
    struct cap_node *parent;   /* strong reference while linked */
    struct cap_node *children; /* first child (sibling chain) */
    struct cap_node *sibling;  /* next child of the same parent */
    uint32_t refs;             /* handle slots + children */
} cap_node_t;

/* Create a root capability (no parent) referencing `object` with a
 * validated, object-type-specific rights mask. The object receives
 * one additional reference owned by the new capability node. */
cap_node_t *cap_node_create_root(kernel_object_t *object, uint32_t rights);
/* Acquire another reference to a live capability node. */
bool cap_node_ref(cap_node_t *node);
/* Create a derived capability: rights must be a non-empty, strict
 * subset of source rights and valid for the source object type.
 * Returns null on invalid mask, revoked source or allocation failure. */
cap_node_t *cap_node_derive(cap_node_t *source, uint32_t rights);
/* Revoke a node and its entire descendant subtree. Returns the number
 * of nodes marked (0 for null/already-revoked input). */
uint32_t cap_node_revoke(cap_node_t *node);
/* Drop one reference (a handle slot or a child link); frees the node
 * and releases the object when the last reference disappears. */
void cap_node_unref(cap_node_t *node);
/* Does `rights` grant every bit in `required`? */
bool cap_node_rights_check(const cap_node_t *node, uint32_t required);

#endif /* RADISHOS_KERNEL_CAPABILITY_CAPABILITY_H */

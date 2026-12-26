#ifndef RADISHOS_KERNEL_CAPABILITY_OBJECT_H
#define RADISHOS_KERNEL_CAPABILITY_OBJECT_H

#include <stdbool.h>
#include <stdint.h>

/* Common header for every kernel object reachable through a
 * capability. Objects are reference counted: each capability node
 * holds one reference, released when the node is destroyed. */
typedef struct kernel_object {
    uint32_t type; /* RADISH_OBJECT_* */
    uint32_t refs;
    void (*release)(struct kernel_object *object);
} kernel_object_t;

void kernel_object_init(kernel_object_t *object, uint32_t type,
                        void (*release)(kernel_object_t *));
bool kernel_object_ref(kernel_object_t *object);
bool kernel_object_unref(kernel_object_t *object);

#endif /* RADISHOS_KERNEL_CAPABILITY_OBJECT_H */

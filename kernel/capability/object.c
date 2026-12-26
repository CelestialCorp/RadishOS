#include "object.h"

void kernel_object_init(kernel_object_t *object, uint32_t type,
                        void (*release)(kernel_object_t *))
{
    if (object == 0) return;
    object->type = type;
    object->refs = 1u; /* creator's reference */
    object->release = release;
}

bool kernel_object_ref(kernel_object_t *object)
{
    if (object == 0 || object->refs == 0u || object->refs == UINT32_MAX)
        return false;
    ++object->refs;
    return true;
}

bool kernel_object_unref(kernel_object_t *object)
{
    if (object == 0 || object->refs == 0u) return false;
    --object->refs;
    if (object->refs == 0u) {
        if (object->release != 0) object->release(object);
        return true;
    }
    return true;
}

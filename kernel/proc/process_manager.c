#include "process_manager.h"
#include "mm/heap.h"
#include <abi/capability.h>

typedef struct process_manager_object {
    kernel_object_t object;
} process_manager_object_t;

static process_manager_object_t process_manager;
static bool process_manager_ready;

static void process_manager_release(kernel_object_t *object)
{
    (void)object;
}

bool process_manager_init(void)
{
    if (process_manager_ready) return true;
    process_manager = (process_manager_object_t){0};
    kernel_object_init(&process_manager.object,
                       RADISH_OBJECT_PROCESS_MANAGER,
                       process_manager_release);
    process_manager_ready = true;
    return true;
}

kernel_object_t *process_manager_object(void)
{
    return process_manager_ready ? &process_manager.object : 0;
}

#ifndef RADISHOS_KERNEL_PROC_PROCESS_MANAGER_H
#define RADISHOS_KERNEL_PROC_PROCESS_MANAGER_H

#include <stdbool.h>
#include "capability/object.h"

bool process_manager_init(void);
kernel_object_t *process_manager_object(void);

#endif

#include "driver.h"

driver_t g_drivers[DRIVER_MAX];
uint32_t g_driver_count = 0u;

uint32_t driver_register(const char *name,
                         const uint32_t *supported_types,
                         uint32_t supported_type_count,
                         radish_handle_t endpoint)
{
    if (g_driver_count >= DRIVER_MAX) return DRIVER_MAX;
    if (name == 0 || supported_type_count == 0u || supported_type_count > 8u)
        return DRIVER_MAX;
    if (endpoint == RADISH_HANDLE_INVALID) return DRIVER_MAX;

    driver_t *drv = &g_drivers[g_driver_count];
    drv->id = g_driver_count;
    drv->endpoint = endpoint;
    drv->registered = true;
    drv->supported_type_count = supported_type_count;

    size_t n = 0;
    while (name[n] != 0 && n < sizeof(drv->name) - 1u) {
        drv->name[n] = (char)name[n];
        ++n;
    }
    drv->name[n] = 0;

    for (uint32_t i = 0; i < supported_type_count; ++i)
        drv->supported_types[i] = supported_types[i];

    g_driver_count++;
    return drv->id;
}

driver_t *driver_get(uint32_t index)
{
    if (index >= g_driver_count) return 0;
    return &g_drivers[index];
}

driver_t *driver_find_for_type(uint32_t type)
{
    for (uint32_t i = 0; i < g_driver_count; ++i) {
        if (!g_drivers[i].registered) continue;
        for (uint32_t j = 0; j < g_drivers[i].supported_type_count; ++j) {
            if (g_drivers[i].supported_types[j] == type)
                return &g_drivers[i];
        }
    }
    return 0;
}

void driver_unregister(driver_t *drv)
{
    if (drv == 0) return;
    drv->registered = false;
    drv->endpoint = RADISH_HANDLE_INVALID;
    drv->supported_type_count = 0u;
    drv->name[0] = 0;
}

#include "device.h"

#include <abi/errors.h>

device_t g_devices[DEVICE_MAX];
uint32_t g_device_count = 0u;

uint32_t device_register(uint32_t type, uint32_t flags,
                         uint8_t bus, uint8_t dev, uint8_t fn,
                         uint16_t vendor, uint16_t device_id,
                         uint8_t class_code, uint8_t subclass,
                         const uint64_t *bar, uint32_t gsi)
{
    if (g_device_count >= DEVICE_MAX) return DEVICE_MAX;

    /* Controllo duplicati (stesso bus/dev/fn). */
    for (uint32_t i = 0; i < g_device_count; ++i) {
        if (g_devices[i].pci_bus == bus &&
            g_devices[i].pci_device == dev &&
            g_devices[i].pci_function == fn)
            return i; /* già registrato */
    }

    device_t *d = &g_devices[g_device_count];
    d->id = g_device_count;
    d->state = DEV_STATE_NEW;
    d->type = type;
    d->flags = flags;
    d->pci_bus = bus;
    d->pci_device = dev;
    d->pci_function = fn;
    d->pci_vendor_id = vendor;
    d->pci_device_id = device_id;
    d->pci_class_code = class_code;
    d->pci_subclass = subclass;
    if (bar != 0) {
        for (uint32_t b = 0; b < 6u; ++b) d->bar[b] = bar[b];
    }
    d->gsi = gsi;
    d->cap_handle = RADISH_HANDLE_INVALID;
    d->cap_granted = false;
    d->driver_endpoint = RADISH_HANDLE_INVALID;
    d->driver_bound = false;

    g_device_count++;
    return d->id;
}

device_t *device_get(uint32_t index)
{
    if (index >= g_device_count) return 0;
    return &g_devices[index];
}

device_t *device_find_pci(uint8_t bus, uint8_t dev, uint8_t fn)
{
    for (uint32_t i = 0; i < g_device_count; ++i) {
        if (g_devices[i].pci_bus == bus &&
            g_devices[i].pci_device == dev &&
            g_devices[i].pci_function == fn)
            return &g_devices[i];
    }
    return 0;
}

bool device_set_state(device_t *d, device_state_t state)
{
    if (d == 0) return false;
    d->state = state;
    return true;
}

bool device_bind_driver(device_t *d, radish_handle_t driver_endpoint)
{
    if (d == 0 || driver_endpoint == RADISH_HANDLE_INVALID) return false;
    d->driver_endpoint = driver_endpoint;
    d->driver_bound = true;
    return device_set_state(d, DEV_STATE_BOUND);
}

void device_unbind_all(device_t *d)
{
    if (d == 0) return;
    d->driver_endpoint = RADISH_HANDLE_INVALID;
    d->driver_bound = false;
    d->cap_granted = false;
    device_set_state(d, DEV_STATE_OFFLINE);
}

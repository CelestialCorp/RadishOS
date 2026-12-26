/* Integration test for the M6 Device Manager.
 *
 * Validates registry operations, device registration, duplicate
 * detection, driver binding/unbinding, state transitions and cleanup.
 * Runs on the host against the devmgr object files.
 */
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "device.h"
#include "driver.h"

static int failures = 0;

#define CHECK(cond, name)                                              \
    do {                                                               \
        if (!(cond)) {                                                 \
            fprintf(stderr, "test-devmgr: FAIL %s\n", name);           \
            ++failures;                                                \
        } else {                                                       \
            printf("test-devmgr: PASS %s\n", name);                    \
        }                                                              \
    } while (0)

int main(void)
{
    /* Reset registry state. */
    g_device_count = 0u;

    /* --- registration --- */
    uint64_t bar1[6] = { 0xfec00000ull, 0ull, 0ull, 0ull, 0ull, 0ull };
    uint32_t id1 = device_register(RADISH_DEVICE_VIRTIO_BLOCK, 0u,
                                   0u, 0u, 0u, 0x1af4u, 0x1042u,
                                   0x01u, 0x02u, bar1, 0u);
    CHECK(id1 == 0u, "device_register first device");
    CHECK(g_device_count == 1u, "device count after first register");

    /* Duplicate registration (same bus/dev/fn) returns existing id. */
    uint32_t id_dup = device_register(RADISH_DEVICE_VIRTIO_BLOCK, 0u,
                                      0u, 0u, 0u, 0x1af4u, 0x1042u,
                                      0x01u, 0x02u, bar1, 0u);
    CHECK(id_dup == 0u, "device_register duplicate returns same id");
    CHECK(g_device_count == 1u, "device count unchanged after duplicate");

    /* Second distinct device. */
    uint64_t bar2[6] = { 0xfec10000ull, 0ull, 0ull, 0ull, 0ull, 0ull };
    uint32_t id2 = device_register(RADISH_DEVICE_PCI_BRIDGE, 0u,
                                   0u, 1u, 0u, 0x8086u, 0x1237u,
                                   0x06u, 0x00u, bar2, 2u);
    CHECK(id2 == 1u, "device_register second device");
    CHECK(g_device_count == 2u, "device count after second register");

    /* Registry full: try to register more than DEVICE_MAX. */
    for (uint32_t i = 2; i < DEVICE_MAX; ++i) {
        device_register(RADISH_DEVICE_ATA, 0u, 0u, (uint8_t)i, 0u,
                        0x1000u + i, 0x2000u + i, 0x01u, 0x01u, 0ull, 0u);
    }
    CHECK(g_device_count == DEVICE_MAX, "device registry at capacity");
    uint32_t id_overflow = device_register(RADISH_DEVICE_ATA, 0u, 0u, 99u, 0u,
                                           0x9000u, 0x9000u, 0x01u, 0x01u, 0ull, 0u);
    CHECK(id_overflow == DEVICE_MAX, "device_register when full returns max");

    /* --- lookup --- */
    device_t *d1 = device_get(0u);
    CHECK(d1 != 0, "device_get existing id");
    CHECK(d1->id == 0u, "device_get id matches");
    CHECK(d1->type == RADISH_DEVICE_VIRTIO_BLOCK, "device_get type matches");

    device_t *d_none = device_get(DEVICE_MAX);
    CHECK(d_none == 0, "device_get out of range returns null");

    device_t *d_pci = device_find_pci(0u, 0u, 0u);
    CHECK(d_pci != 0, "device_find_pci existing device");
    CHECK(d_pci->id == 0u, "device_find_pci returns first device");

    device_t *d_nope = device_find_pci(99u, 99u, 99u);
    CHECK(d_nope == 0, "device_find_pci missing device returns null");

    /* --- state transitions --- */
    CHECK(device_set_state(d1, DEV_STATE_PROBING), "device_set_state to PROBING");
    CHECK(d1->state == DEV_STATE_PROBING, "device state is PROBING");
    CHECK(device_set_state(d1, DEV_STATE_BOUND), "device_set_state to BOUND");
    CHECK(d1->state == DEV_STATE_BOUND, "device state is BOUND");
    CHECK(device_set_state(d1, DEV_STATE_ONLINE), "device_set_state to ONLINE");
    CHECK(d1->state == DEV_STATE_ONLINE, "device state is ONLINE");

    /* --- driver bind/unbind --- */
    CHECK(device_bind_driver(d1, 0x101u), "device_bind_driver");
    CHECK(d1->driver_bound, "device driver_bound flag set");
    CHECK(d1->driver_endpoint == 0x101u, "device driver_endpoint stored");

    device_t *d2 = device_get(1u);
    CHECK(!device_bind_driver(d2, 0x0u), "device_bind_driver with invalid endpoint fails");

    device_unbind_all(d1);
    CHECK(!d1->driver_bound, "device_unbind_all clears driver binding");
    CHECK(d1->state == DEV_STATE_OFFLINE, "device_unbind_all sets OFFLINE");

    /* --- driver registry --- */
    g_driver_count = 0u;
    uint32_t types[1] = { RADISH_DEVICE_VIRTIO_BLOCK };
    uint32_t drv_id = driver_register("virtio-blk", types, 1u, 0x202u);
    CHECK(drv_id == 0u, "driver_register first driver");
    CHECK(g_driver_count == 1u, "driver count after first register");

    driver_t *drv = driver_get(0u);
    CHECK(drv != 0, "driver_get existing id");
    CHECK(strcmp(drv->name, "virtio-blk") == 0, "driver_get name matches");
    CHECK(drv->registered, "driver registered flag set");

    driver_t *drv_found = driver_find_for_type(RADISH_DEVICE_VIRTIO_BLOCK);
    CHECK(drv_found != 0, "driver_find_for_type finds matching driver");
    CHECK(drv_found->id == 0u, "driver_find_for_type returns correct id");

    driver_t *drv_notfound = driver_find_for_type(RADISH_DEVICE_ATA);
    CHECK(drv_notfound == 0, "driver_find_for_type missing type returns null");

    driver_unregister(drv);
    CHECK(!drv->registered, "driver_unregister clears flag");
    drv_found = driver_find_for_type(RADISH_DEVICE_VIRTIO_BLOCK);
    CHECK(drv_found == 0, "driver_find_for_type returns null after unregister");

    /* --- cleanup --- */
    g_device_count = 0u;
    g_driver_count = 0u;

    if (failures == 0) {
        printf("test-devmgr: ALL PASS\n");
        return 0;
    }
    fprintf(stderr, "test-devmgr: %d failure(s)\n", failures);
    return 1;
}

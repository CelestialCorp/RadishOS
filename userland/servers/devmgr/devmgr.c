#include "devmgr.h"
#include "device.h"
#include "driver.h"

#include <abi/errors.h>
#include <abi/ipc.h>
#include <abi/syscall.h>
#include <radish.h>

/* Message type per il protocollo devmgr <-> driver. */
#define DEVMSG_DRIVER_REGISTER 1u
#define DEVMSG_DRIVER_UNREGISTER 2u
#define DEVMSG_PROBE_REQUEST 3u
#define DEVMSG_BIND_RESPONSE 4u
#define DEVMSG_DEVICE_LIST_REQUEST 5u

/* Numero massimo di entry da enumerare in una volta. */
#define DEV_ENUMERATE_MAX 32u

static void devmgr_log(const char *msg)
{
    printf("[devmgr] %s\n", msg);
}

static void devmgr_log_u64(const char *msg, uint64_t val)
{
    printf("[devmgr] %s: %llu\n", msg, (unsigned long long)val);
}

/* Inviare una risposta IPC a un endpoint. */
static bool devmgr_send_reply(radish_handle_t endpoint,
                              uint16_t msg_type, uint64_t request_id)
{
    radish_ipc_header_t header;
    header.version = RADISH_IPC_VERSION;
    header.type = msg_type;
    header.length = 0;
    header.request_id = request_id;
    header.cap_handle = 0u;
    header.flags = 0u;

    int64_t rc = radish_ipc_send(endpoint, (const void *)&header,
                                 RADISH_IPC_HEADER_SIZE,
                                 RADISH_IPC_NONBLOCK,
                                 RADISH_HANDLE_INVALID, 0u);
    return rc >= 0;
}

/* Gestire un messaggio di registrazione driver. */
static void devmgr_handle_driver_register(const radish_ipc_header_t *hdr,
                                          const uint8_t *payload,
                                          uint32_t payload_len,
                                          radish_handle_t sender_endpoint)
{
    (void)payload; (void)payload_len;
    char name[32];
    size_t n = 0;
    while (n < sizeof(name) - 1u && n < payload_len && payload[n] != 0) {
        name[n] = (char)payload[n];
        ++n;
    }
    name[n] = 0;

    printf("[devmgr] driver registered: %s\n", name);

    /* Registrare il driver. */
    uint32_t types[1] = { RADISH_DEVICE_NONE };
    uint32_t drv_id = driver_register(name, types, 1u, sender_endpoint);
    if (drv_id == DRIVER_MAX) {
        devmgr_send_reply(sender_endpoint, DEVMSG_DRIVER_REGISTER,
                          hdr->request_id);
        return;
    }
    devmgr_send_reply(sender_endpoint, DEVMSG_DRIVER_REGISTER,
                      hdr->request_id);
}

/* Gestire una richiesta di lista dispositivi. */
static void devmgr_handle_device_list_request(const radish_ipc_header_t *hdr,
                                              radish_handle_t sender_endpoint)
{
    radish_ipc_header_t h;
    h.version = RADISH_IPC_VERSION;
    h.type = DEVMSG_DEVICE_LIST_REQUEST;
    h.length = sizeof(uint32_t);
    h.request_id = hdr->request_id;
    h.cap_handle = 0u;
    h.flags = 0u;
    radish_ipc_send(sender_endpoint, (const void *)&h, RADISH_IPC_HEADER_SIZE,
                    RADISH_IPC_NONBLOCK, RADISH_HANDLE_INVALID, 0u);
    uint32_t payload = g_device_count;
    radish_ipc_send(sender_endpoint, (const void *)&payload, sizeof(uint32_t),
                    RADISH_IPC_NONBLOCK, RADISH_HANDLE_INVALID, 0u);
}

/* Loop principale del devmgr. */
void devmgr_main(void)
{
    devmgr_log("starting");

    /* 1. Enumerare dispositivi PCI tramite syscall. */
    radish_device_entry_t entries[DEV_ENUMERATE_MAX];
    long rc = radish_device_enumerate(entries, DEV_ENUMERATE_MAX);
    if (rc < 0) {
        devmgr_log("device enumerate failed");
    } else {
        devmgr_log_u64("devices enumerated", (uint64_t)rc);
        for (long i = 0; i < rc; ++i) {
            const radish_device_entry_t *e = &entries[i];
            device_register(e->type, 0u,
                            e->pci_bus, e->pci_device, e->pci_function,
                            e->pci_vendor_id, e->pci_device_id,
                            e->pci_class_code, e->pci_subclass,
                            e->bar, e->gsi);
        }
    }

    /* 2. Creare endpoint IPC per i driver. */
    radish_handle_t devmgr_ep = radish_endpoint_create(0u);
    if (devmgr_ep == RADISH_HANDLE_INVALID) {
        devmgr_log("endpoint create failed");
        radish_process_exit(1);
        return;
    }
    devmgr_log_u64("endpoint", (uint64_t)devmgr_ep);

    /* 3. Loop di ricezione messaggi. */
    for (;;) {
        uint8_t buf[RADISH_IPC_HEADER_SIZE + RADISH_IPC_PAYLOAD_MAX];
        radish_ipc_header_t *hdr = (radish_ipc_header_t *)buf;
        long total = radish_ipc_recv(devmgr_ep, buf, sizeof(buf), 0u, 0);
        if (total < 0) {
            radish_yield();
            continue;
        }
        if ((uint32_t)total < RADISH_IPC_HEADER_SIZE) continue;

        uint16_t msg_type = hdr->type;
        uint64_t req_id = hdr->request_id;
        uint32_t payload_len = hdr->length;
        const uint8_t *payload = buf + RADISH_IPC_HEADER_SIZE;

        switch (msg_type) {
        case DEVMSG_DRIVER_REGISTER:
            devmgr_handle_driver_register(hdr, payload, payload_len,
                                          devmgr_ep);
            break;
        case DEVMSG_DEVICE_LIST_REQUEST:
            devmgr_handle_device_list_request(hdr, devmgr_ep);
            break;
        default:
            devmgr_send_reply(devmgr_ep, msg_type, req_id);
            break;
        }
    }
}

int main(void)
{
    devmgr_main();
    return 0;
}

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

/* Send the single protocol reply for a request: one contiguous
 * header+payload message through the SEND-only reply capability
 * transferred in hdr->cap_handle (ADR 0020), then close the received
 * handle. Requests without a usable reply capability are dropped;
 * hdr->cap_handle is an opaque local handle, never a destination
 * guessed by the server and never this server's own endpoint. */
static void devmgr_send_reply(const radish_ipc_header_t *hdr,
                              const uint8_t *payload, uint32_t payload_len)
{
    radish_handle_t reply_ep = hdr->cap_handle;
    if (reply_ep == RADISH_HANDLE_INVALID) return;
    if (payload_len > RADISH_IPC_PAYLOAD_MAX) payload_len = RADISH_IPC_PAYLOAD_MAX;

    radish_cap_info_t info;
    if (radish_cap_query(reply_ep, &info) != RADISH_OK ||
        info.type != RADISH_OBJECT_ENDPOINT ||
        (info.rights & RADISH_RIGHT_SEND) == 0u) {
        (void)radish_handle_close(reply_ep);
        return;
    }

    uint8_t message[RADISH_IPC_HEADER_SIZE + RADISH_IPC_PAYLOAD_MAX];
    radish_ipc_header_t reply_header;
    reply_header.version = RADISH_IPC_VERSION;
    reply_header.type = hdr->type;
    reply_header.length = payload_len;
    reply_header.request_id = hdr->request_id;
    reply_header.cap_handle = 0u;
    reply_header.flags = 0u;
    __builtin_memcpy(message, &reply_header, RADISH_IPC_HEADER_SIZE);
    if (payload_len > 0u && payload != 0)
        __builtin_memcpy(message + RADISH_IPC_HEADER_SIZE, payload,
                         payload_len);

    (void)radish_ipc_send(reply_ep, message,
                          RADISH_IPC_HEADER_SIZE + payload_len,
                          RADISH_IPC_NONBLOCK, RADISH_HANDLE_INVALID, 0u);
    (void)radish_handle_close(reply_ep);
}

static void devmgr_reply_status(const radish_ipc_header_t *hdr, int64_t status)
{
    devmgr_send_reply(hdr, (const uint8_t *)&status, sizeof(status));
}

/* Gestire un messaggio di registrazione driver.
 * Payload: nome '\0', u32 type_count, u32 types[type_count]. */
static void devmgr_handle_driver_register(const radish_ipc_header_t *hdr,
                                          const uint8_t *payload,
                                          uint32_t payload_len)
{
    char name[32];
    size_t n = 0;
    while (n < payload_len && payload[n] != 0) {
        if (n >= sizeof(name) - 1u) {
            devmgr_reply_status(hdr, RADISH_ERR_TOO_BIG);
            return;
        }
        name[n] = (char)payload[n];
        ++n;
    }
    if (n >= payload_len || payload_len < n + 1u + sizeof(uint32_t)) {
        devmgr_reply_status(hdr, RADISH_ERR_INVALID);
        return;
    }
    name[n] = 0;

    uint32_t type_count = 0u;
    __builtin_memcpy(&type_count, payload + n + 1u, sizeof(uint32_t));
    if (type_count == 0u || type_count > 8u ||
        payload_len < n + 1u + sizeof(uint32_t) +
                          type_count * sizeof(uint32_t)) {
        devmgr_reply_status(hdr, RADISH_ERR_INVALID);
        return;
    }
    uint32_t types[8];
    __builtin_memcpy(types, payload + n + 1u + sizeof(uint32_t),
                     type_count * sizeof(uint32_t));

    if (hdr->cap_handle == RADISH_HANDLE_INVALID) return; /* cannot reply */

    printf("[devmgr] driver registered: %s\n", name);
    uint32_t drv_id = driver_register(name, types, type_count,
                                      hdr->cap_handle);
    if (drv_id == DRIVER_MAX) {
        devmgr_reply_status(hdr, RADISH_ERR_NOMEM);
        return;
    }
    devmgr_reply_status(hdr, RADISH_OK);
    /* The reply path has closed the one-shot reply handle, so the
     * registry must not keep presenting it as the driver's long-lived
     * endpoint. A separate long-lived channel protocol is deferred
     * (see devmgr.h). */
    driver_t *drv = driver_get(drv_id);
    if (drv != 0) drv->endpoint = RADISH_HANDLE_INVALID;
}

/* Gestire una richiesta di lista dispositivi. The count travels in
 * the same single message as its header (header.length == payload). */
static void devmgr_handle_device_list_request(const radish_ipc_header_t *hdr)
{
    uint32_t payload = g_device_count;
    devmgr_send_reply(hdr, (const uint8_t *)&payload, sizeof(payload));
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
            uint32_t id = device_register(e->type, 0u,
                                          e->pci_bus, e->pci_device,
                                          e->pci_function,
                                          e->pci_vendor_id, e->pci_device_id,
                                          e->pci_class_code, e->pci_subclass,
                                          e->bar, e->gsi);
            if (id == DEVICE_MAX)
                devmgr_log("device registry full, entry skipped");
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
        if (hdr->version != RADISH_IPC_VERSION ||
            hdr->length > RADISH_IPC_PAYLOAD_MAX ||
            (uint32_t)total != RADISH_IPC_HEADER_SIZE + hdr->length)
            continue;

        uint16_t msg_type = hdr->type;
        uint32_t payload_len = hdr->length;
        const uint8_t *payload = buf + RADISH_IPC_HEADER_SIZE;

        switch (msg_type) {
        case DEVMSG_DRIVER_REGISTER:
            devmgr_handle_driver_register(hdr, payload, payload_len);
            break;
        case DEVMSG_DEVICE_LIST_REQUEST:
            devmgr_handle_device_list_request(hdr);
            break;
        default:
            /* Types 2/3/4 (unregister/probe/bind) have no handler yet:
             * answer in-protocol with UNSUPPORTED instead of echoing
             * a reply to ourselves. */
            devmgr_reply_status(hdr, RADISH_ERR_UNSUPPORTED);
            break;
        }
    }
}

int main(void)
{
    devmgr_main();
    return 0;
}

#include <radish.h>
#include <shared/protocol.h>

/* First init process (M5e): runs in Ring 3 from the validated uSTAR
 * initrd, proves the ABI, and exits with the bootstrap success code.
 * No capabilities are granted in M5e; M5f adds the bootstrap device
 * grant defined in shared/protocol.h. */

int main(void)
{
    radish_abi_info_t info;
    if (radish_abi_version(&info, RADISH_ABI_VERSION) != RADISH_OK)
        return (int)RADISH_INIT_EXIT_FAILURE;
    if (info.version < RADISH_ABI_VERSION_MIN_SUPPORTED)
        return (int)RADISH_INIT_EXIT_FAILURE;

    long self = radish_process_id();
    if (self <= 0) return (int)RADISH_INIT_EXIT_FAILURE;
    (void)radish_log(RADISH_LOG_INFO, "init: ring3 online from initrd", 31);

    if (radish_log(RADISH_LOG_INFO, "init: bootstrap ok", 18) != RADISH_OK)
        return (int)RADISH_INIT_EXIT_FAILURE;

    /* M5f: the only capability init ever receives is the bootstrap
     * device (QUERY). A missing device is a valid state; any other
     * failure means the bounded device contract is broken. */
    radish_device_info_t device;
    long queried = radish_device_query(RADISH_BOOT_HANDLE_FIRST, &device);
    if (queried == (long)RADISH_ERR_BAD_HANDLE) {
        if (radish_log(RADISH_LOG_INFO, "init: no bootstrap device", 25) !=
            RADISH_OK)
            return (int)RADISH_INIT_EXIT_FAILURE;
    } else if (queried == (long)RADISH_OK) {
        if (device.type != RADISH_DEVICE_VIRTIO_BLOCK ||
            device.block_size == 0 || device.block_count == 0)
            return (int)RADISH_INIT_EXIT_FAILURE;
        if (radish_log(RADISH_LOG_INFO, "init: virtio-blk query ok", 25) !=
            RADISH_OK)
            return (int)RADISH_INIT_EXIT_FAILURE;
    } else {
        return (int)RADISH_INIT_EXIT_FAILURE;
    }

    radish_handle_t process_manager = RADISH_HANDLE_INVALID;
    for (radish_handle_t handle = RADISH_BOOT_HANDLE_FIRST;
         handle <= RADISH_BOOT_HANDLE(2u); ++handle) {
        radish_cap_info_t cap;
        if (radish_cap_query(handle, &cap) == RADISH_OK &&
            cap.type == RADISH_OBJECT_PROCESS_MANAGER &&
            (cap.rights & RADISH_RIGHT_SPAWN) != 0u) {
            process_manager = handle;
            break;
        }
    }
    if (process_manager == RADISH_HANDLE_INVALID)
        return (int)RADISH_INIT_EXIT_FAILURE;

    static const char supervisor_path[] = "boot/supervisor";
    radish_spawn_info_t spawn;
    spawn.image_path_pointer = (radish_u64)(uintptr_t)supervisor_path;
    spawn.image_path_length = sizeof(supervisor_path);
    spawn.process_manager_handle = process_manager;
    spawn.reserved0 = 0u;
    spawn.reserved1 = 0u;
    spawn.reserved2 = 0u;
    spawn.reserved3 = 0u;
    long supervisor_pid = radish_process_spawn(&spawn);
    if (supervisor_pid <= 0)
        return (int)RADISH_INIT_EXIT_FAILURE;

    radish_wait_info_t wait;
    wait.pid = 0u;
    wait.exit_code = 0;
    wait.reason = RADISH_PROCESS_REASON_NONE;
    wait.reserved0 = 0u;
    wait.fault_detail = 0u;
    wait.state = 0u;
    wait.reserved1 = 0u;
    long waited = radish_process_wait((radish_u64)supervisor_pid, &wait);
    if (waited != RADISH_OK)
        return (int)RADISH_INIT_EXIT_FAILURE;
    if (wait.pid != (radish_u64)supervisor_pid ||
        wait.reason != RADISH_PROCESS_REASON_EXIT ||
        wait.exit_code != RADISH_OK)
        return (int)RADISH_INIT_EXIT_FAILURE;
    return (int)RADISH_INIT_EXIT_SUCCESS;
}

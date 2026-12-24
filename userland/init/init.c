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
    return (int)RADISH_INIT_EXIT_SUCCESS;
}

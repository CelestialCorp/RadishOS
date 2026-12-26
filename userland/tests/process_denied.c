#include <radish.h>
#include <shared/protocol.h>

int main(void)
{
    const radish_u64 self_pid = (radish_u64)radish_process_id();
    radish_cap_info_t cap = {0};
    if (self_pid == 0u ||
        radish_cap_query(RADISH_BOOT_HANDLE_FIRST, &cap) !=
            RADISH_ERR_BAD_HANDLE)
        return 1;

    static const char child_path[] = "test/process-exit";
    radish_spawn_info_t spawn = {0};
    spawn.image_path_pointer = (radish_u64)(uintptr_t)child_path;
    spawn.image_path_length = sizeof(child_path);
    spawn.process_manager_handle = RADISH_BOOT_HANDLE_FIRST;
    if (radish_process_spawn(&spawn) != RADISH_ERR_DENIED)
        return 2;

    long endpoint = radish_endpoint_create(0u);
    if (endpoint < 0) return 3;
    spawn.process_manager_handle = (radish_handle_t)endpoint;
    if (radish_process_spawn(&spawn) != RADISH_ERR_TYPE) return 4;
    if (radish_handle_close((radish_handle_t)endpoint) != RADISH_OK)
        return 5;

    radish_wait_info_t wait = {0};
    if (radish_process_wait(self_pid, &wait) != RADISH_ERR_DENIED)
        return 6;
    return 0;
}

#include <radish.h>
#include <shared/protocol.h>

#define REQUIRE(condition, code) \
    do {                         \
        if (!(condition)) return (code); \
    } while (0)

static long spawn_image(const char *path, radish_handle_t manager)
{
    radish_spawn_info_t spawn = {0};
    spawn.image_path_pointer = (radish_u64)(uintptr_t)path;
    spawn.image_path_length = strlen(path) + 1u;
    spawn.process_manager_handle = manager;
    return radish_process_spawn(&spawn);
}

static bool wait_result_valid(const radish_wait_info_t *wait,
                              radish_u64 pid, radish_i64 exit_code,
                              radish_u32 reason, radish_u64 fault_detail)
{
    return wait->pid == pid && wait->exit_code == exit_code &&
           wait->reason == reason && wait->fault_detail == fault_detail &&
           wait->state == 1u && wait->reserved0 == 0u &&
           wait->reserved1 == 0u;
}

int main(void)
{
    const radish_handle_t manager = RADISH_BOOT_HANDLE_FIRST;
    const radish_u64 self_pid = (radish_u64)radish_process_id();
    REQUIRE(self_pid != 0u, 1);

    REQUIRE(spawn_image("test/no-such-image", manager) ==
                RADISH_ERR_NOT_FOUND,
            2);
    REQUIRE(spawn_image("test/process-invalid", manager) ==
                RADISH_ERR_INVALID,
            3);
    radish_cap_info_t cap = {0};
    REQUIRE(radish_cap_query(RADISH_BOOT_HANDLE(2u), &cap) == RADISH_OK,
            4);
    REQUIRE(cap.type == RADISH_OBJECT_PROCESS_MANAGER &&
                (cap.rights & RADISH_RIGHT_SPAWN) == 0u,
            5);
    REQUIRE(spawn_image("test/process-exit", RADISH_BOOT_HANDLE(2u)) ==
                RADISH_ERR_DENIED,
            6);

    radish_spawn_info_t malformed = {0};
    static const char valid_path[] = "test/process-exit";
    malformed.image_path_pointer = (radish_u64)(uintptr_t)valid_path;
    malformed.image_path_length = sizeof(valid_path);
    malformed.process_manager_handle = manager;
    malformed.reserved2 = 1u;
    REQUIRE(radish_process_spawn(&malformed) == RADISH_ERR_INVALID, 7);

    malformed.reserved2 = 0u;
    malformed.image_path_pointer = RADISH_USER_HALF_LIMIT;
    malformed.image_path_length = 1u;
    REQUIRE(radish_process_spawn(&malformed) == RADISH_ERR_FAULT, 8);

    static const char unterminated_path[] = {'x', 'y'};
    malformed.image_path_pointer =
        (radish_u64)(uintptr_t)unterminated_path;
    malformed.image_path_length = sizeof(unterminated_path);
    REQUIRE(radish_process_spawn(&malformed) == RADISH_ERR_INVALID, 9);

    REQUIRE(radish_process_wait_flags(0u, RADISH_PROCESS_WAIT_NONBLOCK,
                                      &(radish_wait_info_t){0}) ==
                RADISH_ERR_NOT_FOUND,
            10);
    REQUIRE(radish_process_wait_flags(
                self_pid, RADISH_PROCESS_WAIT_FLAGS_MASK + 1u,
                &(radish_wait_info_t){0}) == RADISH_ERR_INVALID,
            11);
    REQUIRE(radish_process_wait_flags(
                self_pid, RADISH_PROCESS_WAIT_NONBLOCK,
                (radish_wait_info_t *)(uintptr_t)RADISH_USER_HALF_LIMIT) ==
                RADISH_ERR_INVALID,
            12);
    REQUIRE(radish_process_wait(self_pid, &(radish_wait_info_t){0}) ==
                RADISH_ERR_DENIED,
            13);

    REQUIRE(radish_cap_query(manager, &cap) == RADISH_OK, 14);
    REQUIRE(cap.type == RADISH_OBJECT_PROCESS_MANAGER &&
                (cap.rights & RADISH_RIGHT_SPAWN) != 0u,
            15);

    long exit_pid = spawn_image("test/process-exit", manager);
    REQUIRE(exit_pid > 0 && (radish_u64)exit_pid > self_pid, 16);
    radish_wait_info_t wait = {0};
    long nonblocking = radish_process_wait_flags(
        (radish_u64)exit_pid, RADISH_PROCESS_WAIT_NONBLOCK, &wait);
    REQUIRE(nonblocking == RADISH_ERR_AGAIN || nonblocking == RADISH_OK, 17);
    if (nonblocking == RADISH_ERR_AGAIN)
        REQUIRE(radish_process_wait((radish_u64)exit_pid, &wait) == RADISH_OK,
                18);
    REQUIRE(wait_result_valid(&wait, (radish_u64)exit_pid, 37,
                              RADISH_PROCESS_REASON_EXIT, 0u),
            19);
    REQUIRE(radish_process_wait((radish_u64)exit_pid, &wait) ==
                RADISH_ERR_NOT_FOUND,
            20);

    long fault_pid = spawn_image("test/process-fault", manager);
    REQUIRE(fault_pid > exit_pid, 21);
    wait = (radish_wait_info_t){0};
    REQUIRE(radish_process_wait((radish_u64)fault_pid, &wait) == RADISH_OK,
            22);
    REQUIRE(wait_result_valid(&wait, (radish_u64)fault_pid, 0,
                              RADISH_PROCESS_REASON_FAULT,
                              0xffffffff80000000ull),
            23);
    REQUIRE(radish_process_wait((radish_u64)fault_pid, &wait) ==
                RADISH_ERR_NOT_FOUND,
            24);

    long denied_pid = spawn_image("test/process-denied", manager);
    REQUIRE(denied_pid > fault_pid, 25);
    wait = (radish_wait_info_t){0};
    REQUIRE(radish_process_wait((radish_u64)denied_pid, &wait) == RADISH_OK,
            26);
    REQUIRE(wait_result_valid(&wait, (radish_u64)denied_pid, 0,
                              RADISH_PROCESS_REASON_EXIT, 0u),
            27);

    static const char marker[] = "RADISHOS:M6:PROCESS_LIFECYCLE:PASS";
    REQUIRE(radish_log(RADISH_LOG_INFO, marker, sizeof(marker) - 1u) ==
                RADISH_OK,
            28);
    return 0;
}

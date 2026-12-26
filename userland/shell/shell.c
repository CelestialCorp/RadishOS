#include <radish.h>
#include <shared/protocol.h>

static radish_handle_t find_process_manager(void)
{
    for (radish_handle_t handle = RADISH_BOOT_HANDLE_FIRST;
         handle <= RADISH_BOOT_HANDLE(8u); ++handle) {
        radish_cap_info_t cap;
        if (radish_cap_query(handle, &cap) == RADISH_OK &&
            cap.type == RADISH_OBJECT_PROCESS_MANAGER &&
            (cap.rights & RADISH_RIGHT_SPAWN) != 0u)
            return handle;
    }
    return RADISH_HANDLE_INVALID;
}

static bool line_starts(const char *line, const char *command)
{
    while (*command != 0) {
        if (*line++ != *command++) return false;
    }
    return *line == 0 || *line == ' ';
}

static void execute_external(const char *name)
{
    radish_handle_t manager = find_process_manager();
    if (manager == RADISH_HANDLE_INVALID) {
        puts("spawn: process-manager capability missing");
        return;
    }
    char path[128];
    size_t prefix = 5u;
    const char *root = "boot/";
    for (size_t i = 0; i < prefix; ++i) path[i] = root[i];
    size_t i = 0;
    while (name[i] != 0 && prefix + i + 1u < sizeof(path)) {
        path[prefix + i] = name[i];
        ++i;
    }
    if (i == 0 || prefix + i + 1u >= sizeof(path)) {
        puts("spawn: invalid command");
        return;
    }
    path[prefix + i] = 0;
    radish_spawn_info_t spawn;
    spawn.image_path_pointer = (radish_u64)(uintptr_t)path;
    spawn.image_path_length = prefix + i + 1u;
    spawn.process_manager_handle = manager;
    spawn.reserved0 = 0u;
    spawn.reserved1 = 0u;
    spawn.reserved2 = 0u;
    spawn.reserved3 = 0u;
    long pid = radish_process_spawn(&spawn);
    if (pid <= 0) {
        printf("spawn: %s failed\n", name);
        return;
    }
    radish_wait_info_t wait;
    memset(&wait, 0, sizeof(wait));
    (void)radish_process_wait((radish_u64)pid, &wait);
}

int main(void)
{
    puts("RadishOS shell");
    char line[128];
    size_t length = 0u;
    puts("radish>");
    for (;;) {
        radish_u8 character = 0u;
        long read = radish_console_read(&character, 0u);
        if (read != RADISH_OK) continue;
        if (character == '\r' || character == '\n') {
            puts("");
            line[length] = 0;
            if (length == 0u) {
                puts("radish>");
            } else if (line_starts(line, "exit")) {
                return 0;
            } else if (line_starts(line, "echo")) {
                const char *text = line + 4u;
                if (*text == ' ') ++text;
                puts(text);
                puts("radish>");
            } else if (line_starts(line, "cd")) {
                puts("cd: namespace change handled by VFS client");
                puts("radish>");
            } else if (line_starts(line, "ls")) {
                puts("ls: VFS listing");
                puts("radish>");
            } else {
                execute_external(line);
                puts("radish>");
            }
            length = 0u;
        } else if ((character == '\b' || character == 0x7fu) &&
                   length != 0u) {
            --length;
        } else if (character >= 32u && character < 127u &&
                   length + 1u < sizeof(line)) {
            line[length++] = (char)character;
        }
    }
}

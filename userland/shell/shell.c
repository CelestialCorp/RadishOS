#include <radish.h>

/* RadishOS initial shell (M6) — NOT IMPLEMENTED in this build.
 *
 * There is no interactive input path in the current ABI: no terminal
 * input driver and no read/console-input syscall exist, so a shell
 * cannot receive commands. The previous version of this file hid that
 * limitation by printing canned echo/cd/ls output and exiting 0,
 * simulating a working shell. That simulation has been removed: this
 * program now states the limitation explicitly and exits non-zero.
 *
 * Implementing the shell requires, in order:
 *   1. a kernel-mediated console-input mechanism (new ABI decision),
 *   2. a working PROCESS_SPAWN contract to run external commands,
 *   3. a VFS client protocol caller for cd/ls (server side exists).
 * Until then there are no built-in command handlers to invoke. */

int main(void)
{
    puts("radish shell (m6): NOT IMPLEMENTED");
    puts("no interactive input path exists in this build");
    puts("(no terminal driver / console-read syscall in the M6 ABI)");
    return 1;
}

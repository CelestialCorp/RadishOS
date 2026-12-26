# userland/shell — RadishOS initial shell

## Scope

**Status: PARTIAL; not an operational VFS shell.** The current program
reads bytes from the serial console through
`RADISH_SYSCALL_CONSOLE_READ` and has basic line dispatch for `echo` and
`exit`. `ls` prints a placeholder and `cd` does not change directory;
neither command talks to the VFS. The external-command path uses
`RADISH_SYSCALL_PROCESS_SPAWN`, but that does not make VFS-backed shell
commands available.

## Integration blockers

- The VFS server creates a private IPC endpoint, but no VFS endpoint
  capability is granted or otherwise discoverable by the shell.
- The VFS IPC server has no client-facing lookup or directory-list
  operation, and its current server API is not a shell client API.
- Driver registration/probe/binding has no persistent driver channel,
  and there is no process-termination notification for driver cleanup.
- Resolving these blockers requires coordinated bootstrap and lifecycle
  contracts from the process/supervisor work. This shell work does not
  invent or change those interfaces.

The command behavior below is the intended target once the VFS client
and bootstrap contracts are available; it does not describe current
functionality:

- `echo` — print arguments to the serial console
- `cd` — change the current directory (VFS namespace)
- `ls` — list the current directory (VFS root)
- `exit` — terminate the shell with an exit code

## Input/output

The shell writes to the serial console via the libc `printf`/`puts`
wrapper and reads one byte at a time through `RADISH_SYSCALL_CONSOLE_READ`.
External command execution uses `RADISH_SYSCALL_PROCESS_SPAWN` with an
initrd path.

## Commands

### echo [args...]

Print all arguments separated by spaces, followed by a newline.

```
$ echo hello world
hello world
```

### cd [path]

Change the current directory. Without arguments, prints the current directory.
With `..`, goes to the parent. With a path, changes to that directory.

```
$ cd /
$ cd ..
```

### ls

List entries in the current directory.

```
$ ls
boot/
```

### exit [code]

Terminate the shell with the given exit code (default 0).

```
$ exit 0
```

## Build and integration

The shell is built as a freestanding ELF (`userland/shell.elf`) and included
in the initrd as `boot/shell`. Inclusion in the initrd and registration
as a service do not currently provide the shell with a VFS connection.

## Limitations

- No script execution (outside M6 scope).
- No VFS-backed `cd` or `ls`, current-directory persistence, or
  end-to-end interactive shell tests.
- No PATH resolution.

# userland/shell — RadishOS initial shell

## Scope

**Status: IMPLEMENTED (M6 remediation).** The shell reads real serial
input through `RADISH_SYSCALL_CONSOLE_READ`, parses built-in commands,
and uses `RADISH_SYSCALL_PROCESS_SPAWN` for external initrd programs.

Planned scope once the prerequisites below exist:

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
in the initrd as `boot/shell`. The Supervisor registers it as a service
dependent on VFS.

## Limitations

- No script execution (outside M6 scope).
- `cd` and `ls` use M6 status interfaces; persistent VFS namespace
  integration remains covered by the VFS/IPC work package.
- No PATH resolution.

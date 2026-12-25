# userland/shell — RadishOS initial shell

## Scope

**Status: NOT IMPLEMENTED (2026-12-25).** There is no interactive input
path in the current ABI (no terminal driver, no console-read syscall),
so `shell.c` currently only declares that limitation and exits non-zero.
An earlier version printed canned `echo`/`cd`/`ls` output without any
input; that simulation was removed rather than presented as a shell.

Planned scope once the prerequisites below exist:

- `echo` — print arguments to the serial console
- `cd` — change the current directory (VFS namespace)
- `ls` — list the current directory (VFS root)
- `exit` — terminate the shell with an exit code

## Input/output

The shell writes to the serial console via the libc `printf`/`puts` wrapper
(which routes through the kernel log). Interactive command-line input from a
keyboard/terminal requires a terminal input driver and a console-read ABI
decision; neither exists in M6 yet. External command execution additionally
requires the PROCESS_SPAWN contract (open question in ADR 0020).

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

- No interactive command-line input (no terminal driver / read ABI in M6).
- No commands at all in the current build (see Status above).
- No script execution (outside M6 scope).
- No external program execution (no spawn/exec contract in M6).
- No PATH resolution.

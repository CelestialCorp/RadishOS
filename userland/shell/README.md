# userland/shell — RadishOS initial shell

## Scope

The initial shell is a Ring 3 user-space command interpreter for RadishOS
(M6). It runs as a process started by the Supervisor from the initrd and
provides a small set of built-in commands:

- `echo` — print arguments to the serial console
- `cd` — change the current directory (VFS namespace)
- `ls` — list the current directory (VFS root)
- `exit` — terminate the shell with an exit code

## Input/output

The shell writes to the serial console via the libc `printf`/`puts` wrapper
(which routes through the kernel log). Interactive command-line input from a
keyboard/terminal requires a terminal input driver that is outside the M6
scope; the shell's built-in commands are implemented and tested as user-space
logic.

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

- No interactive command-line input (no terminal driver in M6).
- No script execution (outside M6 scope).
- No external program execution (no spawn/exec syscall in M6).
- No PATH resolution; only built-in commands are available.

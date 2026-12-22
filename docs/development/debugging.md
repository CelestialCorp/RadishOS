# Debugging RadishOS with QEMU and GDB

M2 provides a paused QEMU launch with the GDB remote stub enabled.

## Start the guest

Run:

    make debug

QEMU starts with CPU model qemu64, waits before executing the first guest
instruction, and listens for a GDB connection on TCP port 1234. The serial
console remains attached to the terminal.

Alternatively:

    bash tools/debug.sh

## Connect GDB

In another terminal, from the repository root:

    gdb build/kernel-boot.elf
    (gdb) target remote :1234
    (gdb) break kernel_main
    (gdb) continue

Use the ELF with symbols from the exact same build as the running guest.
Do not expose the GDB port on an untrusted network. The default QEMU remote
stub is intended for local development.

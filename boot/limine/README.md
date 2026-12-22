# Limine M1 boot image

RadishOS M1 uses Limine **v12.12.0**, protocol base revision **6**, and the
immutable protocol reference recorded in `toolchain/versions.mk` and ADR
0007. The kernel image is an ELF64 x86-64 non-PIE higher-half executable;
the linker layout is defined in `boot/linker/limine-kernel.ld`.

## Boot configuration

`limine.conf` exposes one RadishOS entry and enables serial diagnostics.
The image builder downloads the pinned Limine archive, verifies its SHA-256,
builds the BIOS and x86-64 UEFI components, then creates a hybrid ISO with:

- BIOS system and CD boot components;
- UEFI CD boot image;
- fallback EFI application at `EFI/BOOT/BOOTX64.EFI`;
- `boot/limine/radishos.elf` and this configuration.

Use `make boot-image` for the standard kernel image. The test images are
created by `make qemu-test`.

## Verification

- BIOS positive boot: marker `RADISHOS:BOOT:PASS`, host exit status 33.
- BIOS injected negative boot: marker `RADISHOS:BOOT:FAIL:INJECTED`, host
  exit status 35.
- UEFI positive boot: matching `OVMF_CODE_4M.fd` and `OVMF_VARS_4M.fd` pair, QEMU CPU `qemu64`, marker
  `RADISHOS:BOOT:PASS`, host exit status 33.

The test harness uses QEMU `isa-debug-exit`; these exit statuses are not
kernel process exit codes. CI preserves serial logs and build artifacts.

## M1 limitations

The kernel replaces the bootloader-provided stack before entering C and copies
the boot information it needs into kernel-owned static structures. It does not
reclaim bootloader memory, install its own GDT/TSS/IDT, enable interrupts, or
initialize APIC/timers. Those responsibilities belong to later milestones.

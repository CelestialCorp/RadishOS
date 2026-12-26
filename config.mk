# RadishOS build configuration — approved LLVM/Clang/LLD 23.1.8 pin (ADR 0013).
# An explicit Clang/LLD command-line override opts into local development mode.
export LC_ALL := C
export LANG := C
CLANG ?= clang-23
LLD ?= ld.lld-23
READELF ?=
READELF_CMD = $(if $(strip $(READELF)),$(READELF),readelf)
OBJDUMP ?= objdump
QEMU ?= qemu-system-x86_64
BUILD_DIR ?= build
RADISHOS_TOOLCHAIN_MODE ?= $(if $(and $(filter command line,$(origin CLANG)),$(filter command line,$(origin LLD))),dev,official)
TARGET := x86_64-unknown-none-elf

COMMON_CFLAGS := --target=$(TARGET) -march=x86-64 -std=c17 -O2 -Wall -Wextra -Werror \
                 -ffreestanding -fno-builtin -fno-stack-protector \
                 -fno-pic -fno-pie -mno-red-zone -mcmodel=kernel \
                 -mgeneral-regs-only
COMMON_ASFLAGS := --target=$(TARGET) -Iinclude -Ikernel -ffreestanding -fno-pic -fno-pie -mno-red-zone
CANARY_LDFLAGS := -nostdlib -static -z max-page-size=0x1000 -T boot/linker/kernel.ld
BOOT_CFLAGS := $(COMMON_CFLAGS) -Iinclude -Ikernel -Ilibk \
               -fno-asynchronous-unwind-tables -fno-unwind-tables
BOOT_ASFLAGS := $(COMMON_ASFLAGS) -Iinclude
BOOT_LDFLAGS := -nostdlib -static -z max-page-size=0x1000 -z noexecstack \
                -T boot/linker/limine-kernel.ld

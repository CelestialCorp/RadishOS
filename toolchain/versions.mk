# Official initial project pin, accepted for M0 closure.
TOOLCHAIN_STATUS := accepted
LLVM_VERSION := 23.1.8
LLVM_RELEASE_TAG := llvmorg-23.1.8
LLVM_RELEASE_URL := https://github.com/llvm/llvm-project/releases/tag/llvmorg-23.1.8
LLVM_LINUX_X64_ARCHIVE_SHA256 := 086f7f95f2273575072ad9adaabb5336eaa81ea3a9636543c08ef956de4e3d9e
LLVM_DEB_VERSION := 1:23.1.8~++20261215074230+8bd1f7f0e771-1~exp1~20261215074251.108
HOST_BINUTILS_DEB_VERSION := 2.42-4ubuntu2.12
HOST_MAKE_DEB_VERSION := 4.3-4.1build2
HOST_GCC_DEB_VERSION := 4:13.2.0-7ubuntu1
HOST_NASM_DEB_VERSION := 2.16.01-1build1
HOST_MTOOLS_DEB_VERSION := 4.0.43-1build1
HOST_XORRISO_DEB_VERSION := 1:1.5.6-1.1ubuntu3
HOST_QEMU_DEB_VERSION := 1:8.2.2+ds-0ubuntu1.20
HOST_PACKAGE_TARGET := ubuntu-24.04
OVMF_DEB_VERSION := 2024.02-2ubuntu0.10

# Debian 13 (trixie) supported versions for local development.
# Not a substitute for the official pin; CI uses Ubuntu 24.04 with pinned packages.
DEBIAN_13_LLVM_VERSION := 19.1.7

# Accepted initial M1 bootloader and protocol references for the x86-64 boot path.
LIMINE_VERSION := 12.12.0
LIMINE_ARCHIVE_URL := https://github.com/Limine-Bootloader/Limine/releases/download/v12.12.0/limine-12.12.0.tar.gz
LIMINE_ARCHIVE_SHA256 := 8c231fc8de9b7e89fce9ba0b9876af0d0000b82b4183662676e4c6189ea6aa23
LIMINE_PROTOCOL_REPOSITORY := https://github.com/Limine-Bootloader/limine-protocol
LIMINE_PROTOCOL_COMMIT := 877c2d4c50e170575f8b8e7fbf7b8fa89b1dc157
LIMINE_BASE_REVISION := 6

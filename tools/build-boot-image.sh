#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
KERNEL_ELF="${1:?usage: build-boot-image.sh KERNEL.ELF OUTPUT.ISO}"
OUTPUT_ISO="${2:?usage: build-boot-image.sh KERNEL.ELF OUTPUT.ISO}"

LIMINE_VERSION="$(sed -n 's/^LIMINE_VERSION := //p' "$ROOT_DIR/toolchain/versions.mk")"
LIMINE_SHA256="$(sed -n 's/^LIMINE_ARCHIVE_SHA256 := //p' "$ROOT_DIR/toolchain/versions.mk")"
LIMINE_URL="$(sed -n 's/^LIMINE_ARCHIVE_URL := //p' "$ROOT_DIR/toolchain/versions.mk")"

test -n "$LIMINE_VERSION"
test -n "$LIMINE_SHA256"
test -n "$LIMINE_URL"
test -f "$KERNEL_ELF"
INITRD_TAR="$ROOT_DIR/build/initrd.tar"
test -f "$INITRD_TAR"

export LC_ALL=C
export LANG=C

CLANG_BIN="${CLANG:-clang-23}"
LLD_BIN="${LLD:-ld.lld-23}"
READELF_BIN="${READELF:-readelf}"

if [[ "$CLANG_BIN" == *"-19" ]]; then
    DEFAULT_OBJCOPY="llvm-objcopy-19"
    DEFAULT_OBJDUMP="llvm-objdump-19"
    DEFAULT_READELF="llvm-readelf-19"
elif [[ "$CLANG_BIN" == *"-23" ]]; then
    DEFAULT_OBJCOPY="llvm-objcopy-23"
    DEFAULT_OBJDUMP="llvm-objdump-23"
    DEFAULT_READELF="llvm-readelf-23"
else
    DEFAULT_OBJCOPY="llvm-objcopy"
    DEFAULT_OBJDUMP="llvm-objdump"
    DEFAULT_READELF="${READELF_BIN}"
fi

THIRD_PARTY_DIR="$ROOT_DIR/build/third_party"
LIMINE_ARCHIVE="$THIRD_PARTY_DIR/limine-$LIMINE_VERSION.tar.gz"
LIMINE_SOURCE="$THIRD_PARTY_DIR/limine-$LIMINE_VERSION"
ISO_ROOT="$ROOT_DIR/build/iso-root"

# Local override: when LIMINE_DIR points at a pre-extracted Limine
# tree (e.g. an offline sandbox without access to the pinned release
# assets), use it instead of downloading and verifying the archive.
# CI never sets LIMINE_DIR, so the pinned URL + SHA256 path remains
# the enforced default.
if [[ -n "${LIMINE_DIR:-}" ]]; then
    test -d "$LIMINE_DIR"
    for required in limine limine-bios.sys limine-bios-cd.bin limine-uefi-cd.bin BOOTX64.EFI; do
        test -f "$LIMINE_DIR/$required"
    done
    test -x "$LIMINE_DIR/limine"
    LIMINE_SOURCE="$LIMINE_DIR"
    echo "build-boot-image: using local Limine tree $LIMINE_DIR (pinned archive verification skipped)"
else
mkdir -p "$THIRD_PARTY_DIR"
if [[ ! -f "$LIMINE_ARCHIVE" ]]; then
    curl --fail --location --retry 3 "$LIMINE_URL" -o "$LIMINE_ARCHIVE"
fi
echo "$LIMINE_SHA256  $LIMINE_ARCHIVE" | sha256sum --check -

if [[ -z "$(find "$LIMINE_SOURCE" -type f -name limine -perm -u+x -print -quit 2>/dev/null)" ]]; then
    rm -rf "$LIMINE_SOURCE"
    tar -xzf "$LIMINE_ARCHIVE" -C "$THIRD_PARTY_DIR"
    test -d "$LIMINE_SOURCE"
    (
        cd "$LIMINE_SOURCE"
        CC_FOR_TARGET="${CC_FOR_TARGET:-$CLANG_BIN}" \
            LD_FOR_TARGET="${LD_FOR_TARGET:-$LLD_BIN}" \
            OBJCOPY_FOR_TARGET="${OBJCOPY_FOR_TARGET:-$DEFAULT_OBJCOPY}" \
            OBJDUMP_FOR_TARGET="${OBJDUMP_FOR_TARGET:-$DEFAULT_OBJDUMP}" \
            READELF_FOR_TARGET="${READELF_FOR_TARGET:-$DEFAULT_READELF}" \
            ./configure --enable-bios --enable-bios-cd --enable-uefi-x86-64 --enable-uefi-cd
        make -j"$(nproc)"
    )
fi

fi

find_file() {
    local name="$1"
    find "$LIMINE_SOURCE" -type f -name "$name" -print -quit
}

LIMINE_TOOL="$(find_file limine)"
BIOS_SYS="$(find_file limine-bios.sys)"
BIOS_CD="$(find_file limine-bios-cd.bin)"
UEFI_CD="$(find_file limine-uefi-cd.bin)"
UEFI_APP="$(find_file BOOTX64.EFI)"

for item in "$LIMINE_TOOL" "$BIOS_SYS" "$BIOS_CD" "$UEFI_CD" "$UEFI_APP"; do
    test -n "$item" && test -f "$item"
done
test -x "$LIMINE_TOOL"

rm -rf "$ISO_ROOT"
mkdir -p "$ISO_ROOT/boot/limine" "$ISO_ROOT/EFI/BOOT"
cp "$KERNEL_ELF" "$ISO_ROOT/boot/limine/radishos.elf"
cp "$ROOT_DIR/boot/limine/limine.conf" "$ISO_ROOT/boot/limine/limine.conf"
cp "$INITRD_TAR" "$ISO_ROOT/boot/initrd.tar"
cp "$BIOS_SYS" "$ISO_ROOT/boot/limine/limine-bios.sys"
cp "$BIOS_CD" "$ISO_ROOT/boot/limine/limine-bios-cd.bin"
cp "$UEFI_CD" "$ISO_ROOT/boot/limine/limine-uefi-cd.bin"
cp "$UEFI_APP" "$ISO_ROOT/EFI/BOOT/BOOTX64.EFI"

mkdir -p "$(dirname "$OUTPUT_ISO")"
xorriso -as mkisofs -R -r -J \
    -b boot/limine/limine-bios-cd.bin \
    -no-emul-boot -boot-load-size 4 -boot-info-table \
    --efi-boot boot/limine/limine-uefi-cd.bin \
    -efi-boot-part --efi-boot-image --protective-msdos-label \
    "$ISO_ROOT" -o "$OUTPUT_ISO"

"$LIMINE_TOOL" bios-install "$OUTPUT_ISO"
echo "Boot image created: $OUTPUT_ISO"

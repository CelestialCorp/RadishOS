CLANG ?= clang
LLD ?= ld.lld
READELF ?= readelf
BUILD_DIR ?= build
TARGET := x86_64-unknown-none-elf

CFLAGS := --target=$(TARGET) -std=c17 -O2 -Wall -Wextra -Werror \
          -ffreestanding -fno-builtin -fno-stack-protector \
          -fno-pic -fno-pie -mno-red-zone -mcmodel=kernel
ASFLAGS := --target=$(TARGET) -ffreestanding -fno-pic -fno-pie -mno-red-zone
LDFLAGS := -nostdlib -static -z max-page-size=0x1000 \
           -T boot/linker/kernel.ld

BOOT_CFLAGS := $(CFLAGS) -Ikernel -fno-asynchronous-unwind-tables -fno-unwind-tables
BOOT_ASFLAGS := $(ASFLAGS)
BOOT_LDFLAGS := -nostdlib -static -z max-page-size=0x1000 -z noexecstack \
                -T boot/linker/limine-kernel.ld

.PHONY: all clean verify verify-negative toolchain-info check-toolchain reproducible \
        boot-kernel verify-boot boot-image qemu-test

all: $(BUILD_DIR)/kernel.elf

$(BUILD_DIR):
	mkdir -p $@

# T1/T2 host-side canary; deliberately separate from the bootable kernel.
$(BUILD_DIR)/entry.o: kernel/boot/entry.S | $(BUILD_DIR)
	$(CLANG) $(ASFLAGS) -c $< -o $@

$(BUILD_DIR)/kernel.o: kernel/canary.c | $(BUILD_DIR)
	$(CLANG) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/kernel.elf: $(BUILD_DIR)/entry.o $(BUILD_DIR)/kernel.o boot/linker/kernel.ld
	$(LLD) $(LDFLAGS) -o $@ $(BUILD_DIR)/entry.o $(BUILD_DIR)/kernel.o

# Validate the canary's actual entry contract, not just its ELF class/machine.
verify: $(BUILD_DIR)/kernel.elf
	$(READELF) -h $< | grep -Eq 'Class:[[:space:]]+ELF64'
	$(READELF) -h $< | grep -Eq 'Machine:[[:space:]]+Advanced Micro Devices X86-64'
	! $(READELF) -l $< | grep -q INTERP
	$(READELF) -SW $< | grep -Eq '[[:space:]]\.text[[:space:]]'
	$(READELF) -Ws $< | awk '$$8 == "_start" && $$4 == "FUNC" && $$5 == "GLOBAL" { print "0x" $$2; found = 1 } END { if (!found) exit 1 }' > $(BUILD_DIR)/entry-symbol.txt
	$(READELF) -h $< | awk '/Entry point address:/ { print $$4 }' > $(BUILD_DIR)/entry-header.txt
	symbol_addr="$$(cat $(BUILD_DIR)/entry-symbol.txt)"; header_addr="$$(cat $(BUILD_DIR)/entry-header.txt)"; test "$$((symbol_addr))" -eq "$$((header_addr))"
	$(READELF) -lW $< | awk '$$1 == "LOAD" { flags = ""; for (i = 7; i <= NF; i++) flags = flags $$i; if (flags ~ /W/ && flags ~ /E/) bad = 1 } END { exit bad }'
	@echo "ELF verification: PASS"

toolchain-info:
	$(CLANG) --version
	$(LLD) --version
	$(READELF) --version

clean:
	rm -rf $(BUILD_DIR)

verify-negative:
	CLANG="$(CLANG)" LLD="$(LLD)" READELF="$(READELF)" bash tools/test-verify-negative.sh

check-toolchain:
	CLANG="$(CLANG)" LLD="$(LLD)" READELF="$(READELF)" bash tools/check-toolchain.sh

reproducible:
	CLANG="$(CLANG)" LLD="$(LLD)" READELF="$(READELF)" bash tools/test-reproducible-build.sh

# M1: Limine higher-half kernel and boot-image path.
$(BUILD_DIR)/boot-entry.o: kernel/boot/entry.S | $(BUILD_DIR)
	$(CLANG) $(BOOT_ASFLAGS) -c $< -o $@

$(BUILD_DIR)/boot-requests.o: kernel/boot/limine_requests.S | $(BUILD_DIR)
	$(CLANG) $(BOOT_ASFLAGS) -c $< -o $@

$(BUILD_DIR)/boot-serial.o: kernel/debug/serial.c kernel/debug/serial.h | $(BUILD_DIR)
	$(CLANG) $(BOOT_CFLAGS) -c $< -o $@

$(BUILD_DIR)/boot-kernel.o: kernel/kernel.c kernel/debug/serial.h | $(BUILD_DIR)
	$(CLANG) $(BOOT_CFLAGS) -c $< -o $@

$(BUILD_DIR)/boot-kernel-test.o: kernel/kernel.c kernel/debug/serial.h | $(BUILD_DIR)
	$(CLANG) $(BOOT_CFLAGS) -DRADISHOS_QEMU_TEST=1 -c $< -o $@

$(BUILD_DIR)/boot-kernel-negative.o: kernel/kernel.c kernel/debug/serial.h | $(BUILD_DIR)
	$(CLANG) $(BOOT_CFLAGS) -DRADISHOS_QEMU_TEST=1 -DRADISHOS_TEST_FORCE_FAILURE=1 -c $< -o $@

$(BUILD_DIR)/kernel-boot.elf: $(BUILD_DIR)/boot-entry.o $(BUILD_DIR)/boot-requests.o $(BUILD_DIR)/boot-serial.o $(BUILD_DIR)/boot-kernel.o boot/linker/limine-kernel.ld
	$(LLD) $(BOOT_LDFLAGS) -o $@ $(filter %.o,$^)

$(BUILD_DIR)/kernel-test.elf: $(BUILD_DIR)/boot-entry.o $(BUILD_DIR)/boot-requests.o $(BUILD_DIR)/boot-serial.o $(BUILD_DIR)/boot-kernel-test.o boot/linker/limine-kernel.ld
	$(LLD) $(BOOT_LDFLAGS) -o $@ $(filter %.o,$^)

$(BUILD_DIR)/kernel-negative.elf: $(BUILD_DIR)/boot-entry.o $(BUILD_DIR)/boot-requests.o $(BUILD_DIR)/boot-serial.o $(BUILD_DIR)/boot-kernel-negative.o boot/linker/limine-kernel.ld
	$(LLD) $(BOOT_LDFLAGS) -o $@ $(filter %.o,$^)

boot-kernel: $(BUILD_DIR)/kernel-boot.elf

verify-boot: $(BUILD_DIR)/kernel-test.elf
	READELF="$(READELF)" bash tools/verify-boot-elf.sh $<

$(BUILD_DIR)/radishos.iso: $(BUILD_DIR)/kernel-boot.elf boot/limine/limine.conf tools/build-boot-image.sh toolchain/versions.mk
	bash tools/build-boot-image.sh $< $@

boot-image: $(BUILD_DIR)/radishos.iso

$(BUILD_DIR)/radishos-test.iso: $(BUILD_DIR)/kernel-test.elf boot/limine/limine.conf tools/build-boot-image.sh toolchain/versions.mk
	bash tools/build-boot-image.sh $< $@

$(BUILD_DIR)/radishos-negative.iso: $(BUILD_DIR)/kernel-negative.elf boot/limine/limine.conf tools/build-boot-image.sh toolchain/versions.mk
	bash tools/build-boot-image.sh $< $@

qemu-test: verify-boot $(BUILD_DIR)/radishos-test.iso $(BUILD_DIR)/radishos-negative.iso
	QEMU="$(QEMU)" bash tools/qemu-boot-test.sh

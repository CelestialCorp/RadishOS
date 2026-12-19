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

.PHONY: all clean verify toolchain-info
all: $(BUILD_DIR)/kernel.elf

$(BUILD_DIR):
	mkdir -p $@

$(BUILD_DIR)/entry.o: kernel/boot/entry.S | $(BUILD_DIR)
	$(CLANG) $(ASFLAGS) -c $< -o $@

$(BUILD_DIR)/kernel.o: kernel/kernel.c | $(BUILD_DIR)
	$(CLANG) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/kernel.elf: $(BUILD_DIR)/entry.o $(BUILD_DIR)/kernel.o boot/linker/kernel.ld
	$(LLD) $(LDFLAGS) -o $@ $(BUILD_DIR)/entry.o $(BUILD_DIR)/kernel.o

verify: $(BUILD_DIR)/kernel.elf
	$(READELF) -h $< | grep -Eq 'Class:[[:space:]]+ELF64'
	$(READELF) -h $< | grep -Eq 'Machine:[[:space:]]+Advanced Micro Devices X86-64'
	! $(READELF) -l $< | grep -q INTERP
	@echo "ELF verification: PASS"

toolchain-info:
	$(CLANG) --version
	$(LLD) --version

clean:
	rm -rf $(BUILD_DIR)

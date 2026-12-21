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

.PHONY: all clean verify verify-negative toolchain-info check-toolchain reproducible
all: $(BUILD_DIR)/kernel.elf

$(BUILD_DIR):
	mkdir -p $@

$(BUILD_DIR)/entry.o: kernel/boot/entry.S | $(BUILD_DIR)
	$(CLANG) $(ASFLAGS) -c $< -o $@

$(BUILD_DIR)/kernel.o: kernel/kernel.c | $(BUILD_DIR)
	$(CLANG) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/kernel.elf: $(BUILD_DIR)/entry.o $(BUILD_DIR)/kernel.o boot/linker/kernel.ld
	$(LLD) $(LDFLAGS) -o $@ $(BUILD_DIR)/entry.o $(BUILD_DIR)/kernel.o

# Validate the canary's actual entry contract, not just its ELF class/machine.
# This is a pipeline canary only; it is not the Limine higher-half image.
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

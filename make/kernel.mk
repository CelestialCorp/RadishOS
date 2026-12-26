# T1/T2 canary — intentionally separate from the Limine boot kernel.
CANARY_OBJECTS := $(BUILD_DIR)/entry.o $(BUILD_DIR)/canary.o

$(BUILD_DIR)/entry.o: kernel/boot/entry.S | $(BUILD_DIR)
	$(CLANG) $(COMMON_ASFLAGS) -c $< -o $@

$(BUILD_DIR)/canary.o: kernel/canary.c | $(BUILD_DIR)
	$(CLANG) $(COMMON_CFLAGS) -c $< -o $@

$(BUILD_DIR)/kernel.elf: $(CANARY_OBJECTS) boot/linker/kernel.ld
	$(LLD) $(CANARY_LDFLAGS) -o $@ $(CANARY_OBJECTS)

all: $(BUILD_DIR)/kernel.elf

verify: $(BUILD_DIR)/kernel.elf
	$(READELF_CMD) -h $< | grep -Eq 'Class:[[:space:]]+ELF64'
	$(READELF_CMD) -h $< | grep -Eq 'Machine:[[:space:]]+Advanced Micro Devices X86-64'
	! $(READELF_CMD) -l $< | grep -q INTERP
	$(READELF_CMD) -SW $< | grep -Eq '[[:space:]]\.text[[:space:]]'
	$(READELF_CMD) -Ws $< | awk '$$8 == "_start" && $$4 == "FUNC" && $$5 == "GLOBAL" { print "0x" $$2; found = 1 } END { if (!found) exit 1 }' > $(BUILD_DIR)/entry-symbol.txt
	$(READELF_CMD) -h $< | awk '/Entry point address:/ { print $$4 }' > $(BUILD_DIR)/entry-header.txt
	symbol_addr="$$(cat $(BUILD_DIR)/entry-symbol.txt)"; header_addr="$$(cat $(BUILD_DIR)/entry-header.txt)"; test "$$((symbol_addr))" -eq "$$((header_addr))"
	$(READELF_CMD) -lW $< | awk '$$1 == "LOAD" { flags = ""; for (i = 7; i <= NF; i++) flags = flags $$i; if (flags ~ /W/ && flags ~ /E/) bad = 1 } END { exit bad }'
	@echo "ELF verification: PASS"

# M1 boot kernel and M2 CPU/exception foundation.
BOOT_C_SOURCES := kernel/boot/limine_requests.c kernel/boot/boot_info.c \
                  kernel/boot/memory_map.c kernel/arch/x86_64/memory/hhdm.c \
                  kernel/arch/x86_64/memory/paging.c kernel/arch/x86_64/memory/tlb.c \
                  kernel/mm/pmm.c kernel/mm/vmm.c kernel/mm/address_space.c \
                  kernel/mm/page_fault.c kernel/mm/heap.c kernel/drivers/serial/serial.c \
                  kernel/drivers/framebuffer/framebuffer.c kernel/debug/log.c kernel/debug/format.c \
                  kernel/panic.c libk/string.c libk/memory.c libk/format.c libk/assert.c \
                  kernel/arch/x86_64/cpu/cpuid.c kernel/arch/x86_64/cpu/cpu.c kernel/arch/x86_64/cpu/msr.c \
                  kernel/arch/x86_64/cpu/tss.c kernel/arch/x86_64/cpu/gdt.c \
                  kernel/arch/x86_64/cpu/idt.c kernel/arch/x86_64/cpu/exceptions.c \
                  kernel/arch/x86_64/cpu/interrupts.c kernel/arch/x86_64/cpu/fpu.c kernel/arch/x86_64/cpu/per_cpu.c \
                  kernel/arch/x86_64/interrupt/pic.c kernel/arch/x86_64/interrupt/apic.c \
                  kernel/arch/x86_64/interrupt/timer.c kernel/mm/slab.c \
                  kernel/proc/task.c kernel/proc/thread.c kernel/proc/context.c \
                  kernel/proc/scheduler.c kernel/proc/wait.c kernel/proc/sync.c \
                  kernel/proc/process_manager.c \
                  kernel/drivers/pci/pci.c \
                  kernel/drivers/dma/buffer.c kernel/drivers/device.c \
                  kernel/drivers/block/virtio_blk.c \
                  kernel/mm/uaccess.c kernel/proc/process.c kernel/proc/elf.c \
                  kernel/capability/object.c kernel/capability/capability.c \
                  kernel/capability/handle_table.c kernel/ipc/endpoint.c \
                  kernel/sys/syscall.c                  kernel/arch/x86_64/cpu/syscall.c \
                  kernel/arch/x86_64/firmware/acpi.c \
                  kernel/arch/x86_64/interrupt/ioapic.c \
                  kernel/initrd/ustar.c kernel/initrd/initrd.c
BOOT_C_OBJECTS := $(patsubst %.c,$(BUILD_DIR)/m1/%.o,$(BOOT_C_SOURCES))
BOOT_ASM_OBJECTS := $(BUILD_DIR)/m1/kernel/boot/entry.o $(BUILD_DIR)/m1/kernel/arch/x86_64/cpu/interrupt-stubs.o $(BUILD_DIR)/m1/kernel/arch/x86_64/cpu/context-switch.o $(BUILD_DIR)/m1/kernel/arch/x86_64/cpu/syscall-entry.o
BOOT_TEST_C_SOURCES := tests/kernel/test.c tests/kernel/test_serial.c tests/kernel/test_exit.c tests/kernel/test_memory.c tests/kernel/test_scheduler.c tests/kernel/test_usermode.c tests/kernel/test_ipc.c tests/kernel/test_capability.c tests/kernel/test_initrd.c tests/kernel/test_process.c tests/kernel/test_dma.c
BOOT_TEST_C_OBJECTS := $(patsubst %.c,$(BUILD_DIR)/m1/%.o,$(BOOT_TEST_C_SOURCES))
BOOT_TEST_ASM_OBJECTS := $(BUILD_DIR)/m1/tests/kernel/usermode-images.o
BOOT_TEST_SYSCALL_OBJECT := $(BUILD_DIR)/m1-test/kernel/sys/syscall.o
BOOT_TEST_KERNEL_OBJECTS := $(filter-out $(BUILD_DIR)/m1/kernel/sys/syscall.o,$(BOOT_C_OBJECTS)) $(BOOT_TEST_SYSCALL_OBJECT)

$(BUILD_DIR)/m1/%.o: %.c | $(BUILD_DIR)
	@mkdir -p $(dir $@)
	$(CLANG) $(BOOT_CFLAGS) -c $< -o $@

$(BOOT_TEST_SYSCALL_OBJECT): kernel/sys/syscall.c | $(BUILD_DIR)
	@mkdir -p $(dir $@)
	$(CLANG) $(BOOT_CFLAGS) -DRADISHOS_QEMU_TEST=1 -c $< -o $@

$(BUILD_DIR)/m1/kernel/boot/entry.o: kernel/boot/entry.S | $(BUILD_DIR)
	@mkdir -p $(dir $@)
	$(CLANG) $(BOOT_ASFLAGS) -c $< -o $@

$(BUILD_DIR)/m1/kernel/arch/x86_64/cpu/interrupt-stubs.o: kernel/arch/x86_64/cpu/interrupts.S | $(BUILD_DIR)
	@mkdir -p $(dir $@)
	$(CLANG) $(BOOT_ASFLAGS) -c $< -o $@

$(BUILD_DIR)/m1/kernel/arch/x86_64/cpu/context-switch.o: kernel/arch/x86_64/cpu/context.s | $(BUILD_DIR)
	@mkdir -p $(dir $@)
	$(CLANG) --target=x86_64-unknown-none-elf -march=x86-64 -c $< -o $@

$(BUILD_DIR)/m1/kernel/arch/x86_64/cpu/syscall-entry.o: kernel/arch/x86_64/cpu/syscall_entry.S | $(BUILD_DIR)
	@mkdir -p $(dir $@)
	$(CLANG) $(BOOT_ASFLAGS) -c $< -o $@

$(BUILD_DIR)/m1/tests/kernel/usermode-images.o: tests/kernel/usermode_images.S $(USERLAND_ELFS) | $(BUILD_DIR)
	@mkdir -p $(dir $@)
	$(CLANG) $(BOOT_ASFLAGS) -c $< -o $@

$(BUILD_DIR)/m1/kernel/kernel.o: kernel/kernel.c | $(BUILD_DIR)
	@mkdir -p $(dir $@)
	$(CLANG) $(BOOT_CFLAGS) -c $< -o $@

$(BUILD_DIR)/m1/kernel/kernel-test.o: kernel/kernel.c | $(BUILD_DIR)
	@mkdir -p $(dir $@)
	$(CLANG) $(BOOT_CFLAGS) -DRADISHOS_QEMU_TEST=1 -c $< -o $@

$(BUILD_DIR)/m1/kernel/kernel-negative.o: kernel/kernel.c | $(BUILD_DIR)
	@mkdir -p $(dir $@)
	$(CLANG) $(BOOT_CFLAGS) -DRADISHOS_QEMU_TEST=1 -DRADISHOS_TEST_FORCE_FAILURE=1 -c $< -o $@

$(BUILD_DIR)/m1/kernel/kernel-exception-negative.o: kernel/kernel.c | $(BUILD_DIR)
	@mkdir -p $(dir $@)
	$(CLANG) $(BOOT_CFLAGS) -DRADISHOS_QEMU_TEST=1 -DRADISHOS_TEST_UNEXPECTED_UD2=1 -c $< -o $@

$(BUILD_DIR)/m1/kernel/kernel-page-fault-negative.o: kernel/kernel.c | $(BUILD_DIR)
	@mkdir -p $(dir $@)
	$(CLANG) $(BOOT_CFLAGS) -DRADISHOS_QEMU_TEST=1 -DRADISHOS_TEST_UNEXPECTED_PF=1 -c $< -o $@

$(BUILD_DIR)/kernel-boot.elf: $(BOOT_ASM_OBJECTS) $(BOOT_C_OBJECTS) $(BUILD_DIR)/m1/kernel/kernel.o boot/linker/limine-kernel.ld
	$(LLD) $(BOOT_LDFLAGS) -o $@ $(BOOT_ASM_OBJECTS) $(BOOT_C_OBJECTS) $(BUILD_DIR)/m1/kernel/kernel.o

$(BUILD_DIR)/kernel-test.elf: $(BOOT_ASM_OBJECTS) $(BOOT_TEST_KERNEL_OBJECTS) $(BOOT_TEST_C_OBJECTS) $(BOOT_TEST_ASM_OBJECTS) $(BUILD_DIR)/m1/kernel/kernel-test.o boot/linker/limine-kernel.ld
	$(LLD) $(BOOT_LDFLAGS) -o $@ $(BOOT_ASM_OBJECTS) $(BOOT_TEST_KERNEL_OBJECTS) $(BOOT_TEST_C_OBJECTS) $(BOOT_TEST_ASM_OBJECTS) $(BUILD_DIR)/m1/kernel/kernel-test.o

$(BUILD_DIR)/kernel-negative.elf: $(BOOT_ASM_OBJECTS) $(BOOT_TEST_KERNEL_OBJECTS) $(BOOT_TEST_C_OBJECTS) $(BOOT_TEST_ASM_OBJECTS) $(BUILD_DIR)/m1/kernel/kernel-negative.o boot/linker/limine-kernel.ld
	$(LLD) $(BOOT_LDFLAGS) -o $@ $(BOOT_ASM_OBJECTS) $(BOOT_TEST_KERNEL_OBJECTS) $(BOOT_TEST_C_OBJECTS) $(BOOT_TEST_ASM_OBJECTS) $(BUILD_DIR)/m1/kernel/kernel-negative.o

$(BUILD_DIR)/kernel-exception-negative.elf: $(BOOT_ASM_OBJECTS) $(BOOT_TEST_KERNEL_OBJECTS) $(BOOT_TEST_C_OBJECTS) $(BOOT_TEST_ASM_OBJECTS) $(BUILD_DIR)/m1/kernel/kernel-exception-negative.o boot/linker/limine-kernel.ld
	$(LLD) $(BOOT_LDFLAGS) -o $@ $(BOOT_ASM_OBJECTS) $(BOOT_TEST_KERNEL_OBJECTS) $(BOOT_TEST_C_OBJECTS) $(BOOT_TEST_ASM_OBJECTS) $(BUILD_DIR)/m1/kernel/kernel-exception-negative.o

$(BUILD_DIR)/kernel-page-fault-negative.elf: $(BOOT_ASM_OBJECTS) $(BOOT_TEST_KERNEL_OBJECTS) $(BOOT_TEST_C_OBJECTS) $(BOOT_TEST_ASM_OBJECTS) $(BUILD_DIR)/m1/kernel/kernel-page-fault-negative.o boot/linker/limine-kernel.ld
	$(LLD) $(BOOT_LDFLAGS) -o $@ $(BOOT_ASM_OBJECTS) $(BOOT_TEST_KERNEL_OBJECTS) $(BOOT_TEST_C_OBJECTS) $(BOOT_TEST_ASM_OBJECTS) $(BUILD_DIR)/m1/kernel/kernel-page-fault-negative.o

.PHONY: all verify boot-kernel verify-boot
boot-kernel: $(BUILD_DIR)/kernel-boot.elf

verify-boot: $(BUILD_DIR)/kernel-boot.elf $(BUILD_DIR)/kernel-test.elf $(BUILD_DIR)/kernel-negative.elf $(BUILD_DIR)/kernel-exception-negative.elf $(BUILD_DIR)/kernel-page-fault-negative.elf
	@set -e; for elf in $^; do \
		CLANG="$(CLANG)" READELF="$(READELF)" OBJDUMP="$(OBJDUMP)" BUILD_DIR="$(BUILD_DIR)" bash tools/verify-boot-elf.sh "$$elf"; \
	done

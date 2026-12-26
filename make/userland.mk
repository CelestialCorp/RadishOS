# RadishOS userland (M5): freestanding static ELFs built with the
# same pinned clang, then embedded into the test kernel by
# tests/kernel/usermode_images.S.

USERLAND_DIR := userland
USER_BUILD := $(BUILD_DIR)/userland

USER_CFLAGS := --target=x86_64-unknown-none-elf -march=x86-64 -std=c17 -O2 \
               -Wall -Wextra -Werror -ffreestanding -fno-builtin \
               -fno-stack-protector -fno-pic -fno-pie -MMD -MP \
               -Iinclude -I$(USERLAND_DIR)/libc -I$(USERLAND_DIR)/servers
USER_LDFLAGS := -nostdlib -static -z max-page-size=0x1000 -z noexecstack

USER_LIBC_SOURCES := $(USERLAND_DIR)/libc/crt0.S \
                     $(USERLAND_DIR)/libc/syscall.c \
                     $(USERLAND_DIR)/libc/string.c \
                     $(USERLAND_DIR)/libc/memory.c \
                     $(USERLAND_DIR)/libc/stdio.c \
                     $(USERLAND_DIR)/libc/stdlib.c
USER_TEST_SOURCES := $(USERLAND_DIR)/tests/usermode_test.c \
                     $(USERLAND_DIR)/tests/process_lifecycle.c \
                     $(USERLAND_DIR)/tests/process_exit.c \
                     $(USERLAND_DIR)/tests/process_fault.c \
                     $(USERLAND_DIR)/tests/process_denied.c \
                     $(USERLAND_DIR)/tests/fault_kernel.c \
                     $(USERLAND_DIR)/tests/fault_null.c \
                     $(USERLAND_DIR)/tests/fault_write.c \
                     $(USERLAND_DIR)/tests/ipc_sender.c \
                     $(USERLAND_DIR)/tests/ipc_receiver.c \
                     $(USERLAND_DIR)/tests/cap_owner.c \
                     $(USERLAND_DIR)/tests/cap_receiver.c \
                     $(USERLAND_DIR)/servers/devmgr/devmgr.c \
                     $(USERLAND_DIR)/servers/devmgr/device.c \
                     $(USERLAND_DIR)/servers/devmgr/driver.c \
                     $(USERLAND_DIR)/servers/vfs/vfs.c \
                     $(USERLAND_DIR)/servers/vfs/mount.c \
                     $(USERLAND_DIR)/servers/vfs/node.c \
                     $(USERLAND_DIR)/servers/filesystems/tmpfs/tmpfs.c \
                     $(USERLAND_DIR)/servers/supervisor/supervisor.c \
                     $(USERLAND_DIR)/servers/supervisor/service.c \
                     $(USERLAND_DIR)/servers/supervisor/restart.c \
                     $(USERLAND_DIR)/shell/shell.c

USER_LIBC_OBJECTS := $(patsubst %,$(USER_BUILD)/%.o,$(USER_LIBC_SOURCES))
USER_TEST_OBJECTS := $(patsubst %,$(USER_BUILD)/%.o,$(USER_TEST_SOURCES))

USERLAND_ELFS := $(USER_BUILD)/usermode_test.elf \
                 $(USER_BUILD)/process_lifecycle.elf \
                 $(USER_BUILD)/process_exit.elf \
                 $(USER_BUILD)/process_fault.elf \
                 $(USER_BUILD)/process_denied.elf \
                 $(USER_BUILD)/fault_kernel.elf \
                 $(USER_BUILD)/fault_null.elf $(USER_BUILD)/fault_write.elf \
                 $(USER_BUILD)/ipc_sender.elf $(USER_BUILD)/ipc_receiver.elf \
                 $(USER_BUILD)/cap_owner.elf $(USER_BUILD)/cap_receiver.elf \
                 $(USER_BUILD)/devmgr.elf \
                 $(USER_BUILD)/vfs.elf \
                 $(USER_BUILD)/supervisor.elf \
                 $(USER_BUILD)/shell.elf

$(USER_BUILD)/%.S.o: %.S | $(BUILD_DIR)
	@mkdir -p $(dir $@)
	$(CLANG) --target=x86_64-unknown-none-elf -march=x86-64 -c $< -o $@

$(USER_BUILD)/%.c.o: %.c | $(BUILD_DIR)
	@mkdir -p $(dir $@)
	$(CLANG) $(USER_CFLAGS) -c $< -o $@

$(USER_BUILD)/usermode_test.elf: $(USER_BUILD)/userland/tests/usermode_test.c.o $(filter-out $(USER_BUILD)/userland/tests/%,$(USER_LIBC_OBJECTS))
	$(LLD) $(USER_LDFLAGS) -o $@ $^

$(USER_BUILD)/process_lifecycle.elf: $(USER_BUILD)/userland/tests/process_lifecycle.c.o $(filter-out $(USER_BUILD)/userland/tests/%,$(USER_LIBC_OBJECTS))
	$(LLD) $(USER_LDFLAGS) -o $@ $^

$(USER_BUILD)/process_exit.elf: $(USER_BUILD)/userland/tests/process_exit.c.o $(filter-out $(USER_BUILD)/userland/tests/%,$(USER_LIBC_OBJECTS))
	$(LLD) $(USER_LDFLAGS) -o $@ $^

$(USER_BUILD)/process_fault.elf: $(USER_BUILD)/userland/tests/process_fault.c.o $(filter-out $(USER_BUILD)/userland/tests/%,$(USER_LIBC_OBJECTS))
	$(LLD) $(USER_LDFLAGS) -o $@ $^

$(USER_BUILD)/process_denied.elf: $(USER_BUILD)/userland/tests/process_denied.c.o $(filter-out $(USER_BUILD)/userland/tests/%,$(USER_LIBC_OBJECTS))
	$(LLD) $(USER_LDFLAGS) -o $@ $^

$(USER_BUILD)/fault_kernel.elf: $(USER_BUILD)/userland/tests/fault_kernel.c.o $(filter-out $(USER_BUILD)/userland/tests/%,$(USER_LIBC_OBJECTS))
	$(LLD) $(USER_LDFLAGS) -o $@ $^

$(USER_BUILD)/fault_null.elf: $(USER_BUILD)/userland/tests/fault_null.c.o $(filter-out $(USER_BUILD)/userland/tests/%,$(USER_LIBC_OBJECTS))
	$(LLD) $(USER_LDFLAGS) -o $@ $^

$(USER_BUILD)/fault_write.elf: $(USER_BUILD)/userland/tests/fault_write.c.o $(filter-out $(USER_BUILD)/userland/tests/%,$(USER_LIBC_OBJECTS))
	$(LLD) $(USER_LDFLAGS) -o $@ $^

$(USER_BUILD)/ipc_sender.elf: $(USER_BUILD)/userland/tests/ipc_sender.c.o $(filter-out $(USER_BUILD)/userland/tests/%,$(USER_LIBC_OBJECTS))
	$(LLD) $(USER_LDFLAGS) -o $@ $^

$(USER_BUILD)/ipc_receiver.elf: $(USER_BUILD)/userland/tests/ipc_receiver.c.o $(filter-out $(USER_BUILD)/userland/tests/%,$(USER_LIBC_OBJECTS))
	$(LLD) $(USER_LDFLAGS) -o $@ $^

$(USER_BUILD)/cap_owner.elf: $(USER_BUILD)/userland/tests/cap_owner.c.o $(filter-out $(USER_BUILD)/userland/tests/%,$(USER_LIBC_OBJECTS))
	$(LLD) $(USER_LDFLAGS) -o $@ $^

$(USER_BUILD)/cap_receiver.elf: $(USER_BUILD)/userland/tests/cap_receiver.c.o $(filter-out $(USER_BUILD)/userland/tests/%,$(USER_LIBC_OBJECTS))
	$(LLD) $(USER_LDFLAGS) -o $@ $^

$(USER_BUILD)/devmgr.elf: $(USER_BUILD)/userland/servers/devmgr/devmgr.c.o $(USER_BUILD)/userland/servers/devmgr/device.c.o $(USER_BUILD)/userland/servers/devmgr/driver.c.o $(filter-out $(USER_BUILD)/userland/tests/%,$(USER_LIBC_OBJECTS))
	$(LLD) $(USER_LDFLAGS) -o $@ $^

$(USER_BUILD)/vfs.elf: $(USER_BUILD)/userland/servers/vfs/vfs.c.o $(USER_BUILD)/userland/servers/vfs/mount.c.o $(USER_BUILD)/userland/servers/vfs/node.c.o $(USER_BUILD)/userland/servers/filesystems/tmpfs/tmpfs.c.o $(filter-out $(USER_BUILD)/userland/tests/%,$(USER_LIBC_OBJECTS))
	$(LLD) $(USER_LDFLAGS) -o $@ $^

$(USER_BUILD)/supervisor.elf: $(USER_BUILD)/userland/servers/supervisor/supervisor.c.o $(USER_BUILD)/userland/servers/supervisor/service.c.o $(USER_BUILD)/userland/servers/supervisor/restart.c.o $(filter-out $(USER_BUILD)/userland/tests/%,$(USER_LIBC_OBJECTS))
	$(LLD) $(USER_LDFLAGS) -o $@ $^

$(USER_BUILD)/shell.elf: $(USER_BUILD)/userland/shell/shell.c.o $(filter-out $(USER_BUILD)/userland/tests/%,$(USER_LIBC_OBJECTS))
	$(LLD) $(USER_LDFLAGS) -o $@ $^

$(USER_BUILD)/init.elf: $(USER_BUILD)/userland/init/init.c.o $(filter-out $(USER_BUILD)/userland/tests/%,$(USER_LIBC_OBJECTS))
	$(LLD) $(USER_LDFLAGS) -o $@ $^

# Deterministic uSTAR initrd (M5e) consumed as a Limine module by
# both the QEMU test images and the CI boot ISO.
INITRD_TAR := $(BUILD_DIR)/initrd.tar

$(INITRD_TAR): $(USER_BUILD)/init.elf $(USER_BUILD)/devmgr.elf $(USER_BUILD)/vfs.elf $(USER_BUILD)/supervisor.elf $(USER_BUILD)/shell.elf $(USER_BUILD)/process_lifecycle.elf $(USER_BUILD)/process_exit.elf $(USER_BUILD)/process_fault.elf $(USER_BUILD)/process_denied.elf tests/fixtures/not_elf.txt tools/mkinitrd.py | $(BUILD_DIR)
	python3 tools/mkinitrd.py $@ boot/init=$(USER_BUILD)/init.elf boot/devmgr=$(USER_BUILD)/devmgr.elf boot/vfs=$(USER_BUILD)/vfs.elf boot/supervisor=$(USER_BUILD)/supervisor.elf boot/shell=$(USER_BUILD)/shell.elf test/process-lifecycle=$(USER_BUILD)/process_lifecycle.elf test/process-exit=$(USER_BUILD)/process_exit.elf test/process-fault=$(USER_BUILD)/process_fault.elf test/process-denied=$(USER_BUILD)/process_denied.elf test/process-invalid=tests/fixtures/not_elf.txt

.PHONY: userland initrd
userland: $(USERLAND_ELFS) $(USER_BUILD)/init.elf
initrd: $(INITRD_TAR)

-include $(USER_LIBC_OBJECTS:.o=.d) $(USER_TEST_OBJECTS:.o=.d)

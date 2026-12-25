.PHONY: check-format verify-negative verify-boot-negative reproducible test-libk test-initrd test-toolchain test

check-format:
	bash tools/check-format.sh

test-toolchain:
	bash tools/test-check-toolchain.sh

verify-boot-negative:
	CLANG="$(CLANG)" LLD="$(LLD)" READELF="$(READELF)" OBJDUMP="$(OBJDUMP)" BUILD_DIR="$(BUILD_DIR)" bash tools/test-verify-boot-elf-negative.sh
verify-negative:
	CLANG="$(CLANG)" LLD="$(LLD)" READELF="$(READELF)" bash tools/test-verify-negative.sh

reproducible:
	CLANG="$(CLANG)" LLD="$(LLD)" READELF="$(READELF)" bash tools/test-reproducible-build.sh

$(BUILD_DIR)/test-libk-string: tests/host/libk/test_string.c tests/host/common/test.h libk/string.c libk/string.h | $(BUILD_DIR)
	$(CLANG) -std=c17 -Wall -Wextra -Werror -Itests/host/common -Ilibk tests/host/libk/test_string.c libk/string.c -o $@

$(BUILD_DIR)/test-libk-memory: tests/host/libk/test_memory.c tests/host/common/test.h libk/memory.c libk/memory.h | $(BUILD_DIR)
	$(CLANG) -std=c17 -Wall -Wextra -Werror -Itests/host/common -Ilibk tests/host/libk/test_memory.c libk/memory.c -o $@

$(BUILD_DIR)/test-libk-format: tests/host/libk/test_format.c tests/host/common/test.h libk/format.c libk/format.h libk/string.c libk/string.h | $(BUILD_DIR)
	$(CLANG) -std=c17 -Wall -Wextra -Werror -Itests/host/common -Ilibk tests/host/libk/test_format.c libk/format.c libk/string.c -o $@

test-libk: $(BUILD_DIR)/test-libk-string $(BUILD_DIR)/test-libk-memory $(BUILD_DIR)/test-libk-format
	$(BUILD_DIR)/test-libk-string
	$(BUILD_DIR)/test-libk-memory
	$(BUILD_DIR)/test-libk-format

$(BUILD_DIR)/test-initrd-fs: tests/integration/test_initrd_fs.c kernel/initrd/ustar.c kernel/initrd/ustar.h $(INITRD_TAR) | $(BUILD_DIR)
	$(CLANG) -std=c17 -Wall -Wextra -Werror -Ikernel/initrd tests/integration/test_initrd_fs.c kernel/initrd/ustar.c -o $@

test-initrd: $(BUILD_DIR)/test-initrd-fs
	$(BUILD_DIR)/test-initrd-fs $(INITRD_TAR)
	python3 tests/integration/test_mkinitrd.py

$(BUILD_DIR)/test-devmgr: tests/integration/test_devmgr.c userland/servers/devmgr/device.c userland/servers/devmgr/driver.c | $(BUILD_DIR)
	$(CLANG) -std=c17 -Wall -Wextra -Werror -Iuserland/servers/devmgr -Iuserland/libc -Iinclude tests/integration/test_devmgr.c userland/servers/devmgr/device.c userland/servers/devmgr/driver.c -o $@

$(BUILD_DIR)/test-vfs: tests/integration/test_vfs.c userland/servers/vfs/vfs.c userland/servers/vfs/mount.c userland/servers/vfs/node.c userland/servers/filesystems/tmpfs/tmpfs.c | $(BUILD_DIR)
	$(CLANG) -std=c17 -Wall -Wextra -Werror -Dmain=vfs_server_main -Iuserland/servers/vfs -Iuserland/servers -Iuserland/libc -Iinclude -c userland/servers/vfs/vfs.c -o $(BUILD_DIR)/test-vfs-vfs.o
	$(CLANG) -std=c17 -Wall -Wextra -Werror -Iuserland/servers/vfs -Iuserland/servers -Iuserland/libc -Iinclude tests/integration/test_vfs.c userland/servers/vfs/mount.c userland/servers/vfs/node.c userland/servers/filesystems/tmpfs/tmpfs.c userland/libc/syscall.c userland/libc/stdio.c userland/libc/string.c userland/libc/memory.c userland/libc/stdlib.c $(BUILD_DIR)/test-vfs-vfs.o -e main -o $@

$(BUILD_DIR)/test-supervisor: tests/integration/test_supervisor.c userland/servers/supervisor/supervisor.c userland/servers/supervisor/service.c userland/servers/supervisor/restart.c | $(BUILD_DIR)
	$(CLANG) -std=c17 -Wall -Wextra -Werror -Dmain=supervisor_server_main -Iuserland/servers/supervisor -Iuserland/libc -Iinclude -c userland/servers/supervisor/supervisor.c -o $(BUILD_DIR)/test-supervisor-supervisor.o
	$(CLANG) -std=c17 -Wall -Wextra -Werror -Iuserland/servers/supervisor -Iuserland/libc -Iinclude tests/integration/test_supervisor.c userland/servers/supervisor/service.c userland/servers/supervisor/restart.c userland/libc/syscall.c userland/libc/stdio.c userland/libc/string.c userland/libc/memory.c userland/libc/stdlib.c $(BUILD_DIR)/test-supervisor-supervisor.o -e main -o $@

test-devmgr: $(BUILD_DIR)/test-devmgr
	$(BUILD_DIR)/test-devmgr

test-vfs: $(BUILD_DIR)/test-vfs
	$(BUILD_DIR)/test-vfs

test-supervisor: $(BUILD_DIR)/test-supervisor
	$(BUILD_DIR)/test-supervisor

test: check-format verify verify-negative test-libk test-initrd test-toolchain test-devmgr test-vfs test-supervisor

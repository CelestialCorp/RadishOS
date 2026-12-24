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

test: check-format verify verify-negative test-libk test-initrd test-toolchain

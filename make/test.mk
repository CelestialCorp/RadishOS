.PHONY: verify-negative reproducible test-libk test
verify-negative:
	CLANG="$(CLANG)" LLD="$(LLD)" READELF="$(READELF)" bash tools/test-verify-negative.sh

reproducible:
	CLANG="$(CLANG)" LLD="$(LLD)" READELF="$(READELF)" bash tools/test-reproducible-build.sh

$(BUILD_DIR)/test-libk-string: tests/host/libk/test_string.c tests/host/common/test.h libk/string.c libk/string.h | $(BUILD_DIR)
	$(CLANG) -std=c17 -Wall -Wextra -Werror -Itests/host/common -Ilibk tests/host/libk/test_string.c libk/string.c -o $@

$(BUILD_DIR)/test-libk-memory: tests/host/libk/test_memory.c tests/host/common/test.h libk/memory.c libk/memory.h | $(BUILD_DIR)
	$(CLANG) -std=c17 -Wall -Wextra -Werror -Itests/host/common -Ilibk tests/host/libk/test_memory.c libk/memory.c -o $@

test-libk: $(BUILD_DIR)/test-libk-string $(BUILD_DIR)/test-libk-memory
	$(BUILD_DIR)/test-libk-string
	$(BUILD_DIR)/test-libk-memory

test: verify verify-negative test-libk

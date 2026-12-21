.PHONY: verify-negative reproducible test-libk test
verify-negative:
	CLANG="$(CLANG)" LLD="$(LLD)" READELF="$(READELF)" bash tools/test-verify-negative.sh

reproducible:
	CLANG="$(CLANG)" LLD="$(LLD)" READELF="$(READELF)" bash tools/test-reproducible-build.sh

$(BUILD_DIR)/test-libk: tests/host/libk/test_libk.c libk/string.c libk/memory.c | $(BUILD_DIR)
	$(CLANG) -std=c17 -Wall -Wextra -Werror -Ilibk $^ -o $@

test-libk: $(BUILD_DIR)/test-libk
	$(BUILD_DIR)/test-libk

test: verify verify-negative test-libk

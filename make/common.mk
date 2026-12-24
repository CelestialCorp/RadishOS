.PHONY: all clean
$(BUILD_DIR): | check-toolchain
	mkdir -p $@

clean:
	rm -rf $(BUILD_DIR)

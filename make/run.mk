.PHONY: boot-image qemu-test
$(BUILD_DIR)/radishos.iso: $(BUILD_DIR)/kernel-boot.elf boot/limine/limine.conf tools/build-boot-image.sh toolchain/versions.mk $(INITRD_TAR)
	CLANG="$(CLANG)" LLD="$(LLD)" bash tools/build-boot-image.sh $< $@

boot-image: $(BUILD_DIR)/radishos.iso

$(BUILD_DIR)/radishos-test.iso: $(BUILD_DIR)/kernel-test.elf boot/limine/limine.conf tools/build-boot-image.sh toolchain/versions.mk $(INITRD_TAR)
	CLANG="$(CLANG)" LLD="$(LLD)" bash tools/build-boot-image.sh $< $@

$(BUILD_DIR)/radishos-negative.iso: $(BUILD_DIR)/kernel-negative.elf boot/limine/limine.conf tools/build-boot-image.sh toolchain/versions.mk $(INITRD_TAR)
	CLANG="$(CLANG)" LLD="$(LLD)" bash tools/build-boot-image.sh $< $@

$(BUILD_DIR)/radishos-exception-negative.iso: $(BUILD_DIR)/kernel-exception-negative.elf boot/limine/limine.conf tools/build-boot-image.sh toolchain/versions.mk $(INITRD_TAR)
	CLANG="$(CLANG)" LLD="$(LLD)" bash tools/build-boot-image.sh $< $@

$(BUILD_DIR)/radishos-page-fault-negative.iso: $(BUILD_DIR)/kernel-page-fault-negative.elf boot/limine/limine.conf tools/build-boot-image.sh toolchain/versions.mk $(INITRD_TAR)
	CLANG="$(CLANG)" LLD="$(LLD)" bash tools/build-boot-image.sh $< $@

qemu-test: verify-boot $(BUILD_DIR)/radishos-test.iso $(BUILD_DIR)/radishos-negative.iso $(BUILD_DIR)/radishos-exception-negative.iso $(BUILD_DIR)/radishos-page-fault-negative.iso
	QEMU="$(QEMU)" bash tools/qemu-boot-test.sh

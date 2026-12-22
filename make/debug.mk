.PHONY: debug
debug: boot-image
	$(QEMU) -machine q35 -cpu qemu64 -m 256M -cdrom $(BUILD_DIR)/radishos.iso \
		-display none -monitor none -serial stdio -no-reboot -S -gdb tcp:127.0.0.1:1234

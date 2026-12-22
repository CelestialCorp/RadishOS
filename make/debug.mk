.PHONY: debug
debug: boot-image
	$(QEMU) -machine q35 -cpu qemu64,+x2apic -m 256M -cdrom $(BUILD_DIR)/radishos.iso \
		-display none -monitor none -serial stdio -no-reboot -S -s

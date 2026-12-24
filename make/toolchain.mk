.PHONY: toolchain-info check-toolchain
toolchain-info:
	$(CLANG) --version
	$(LLD) --version
	$(READELF_CMD) --version

check-toolchain:
	RADISHOS_TOOLCHAIN_MODE="$(RADISHOS_TOOLCHAIN_MODE)" CLANG="$(CLANG)" LLD="$(LLD)" READELF="$(READELF)" bash tools/check-toolchain.sh

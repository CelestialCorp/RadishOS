.PHONY: toolchain-info check-toolchain
toolchain-info:
	$(CLANG) --version
	$(LLD) --version
	$(READELF) --version

check-toolchain:
	CLANG="$(CLANG)" LLD="$(LLD)" READELF="$(READELF)" bash tools/check-toolchain.sh

# Toolchain

The initial kernel canary uses:

- Clang as the C compiler and assembler driver.
- LLD (ld.lld) as the linker.
- Target triple: x86_64-unknown-none-elf.
- GNU readelf for basic ELF validation in the current Makefile.

## Version policy

The project decision is to pin exact LLVM/Clang/LLD versions. The official
version pin is intentionally still pending: the version present in a
development environment must not silently become the project-wide choice.

The first local canary verification used Clang 17.0.0 and LLD 17.0.0. This is
recorded as test-environment information, not as an approved toolchain pin.

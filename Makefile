.DEFAULT_GOAL := all

include config.mk
include make/common.mk
include make/toolchain.mk
include make/userland.mk
include make/kernel.mk
include make/run.mk
include make/test.mk
include make/debug.mk

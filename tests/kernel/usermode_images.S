.section .rodata
/* Embedded ring-3 test programs (M5). The assembler resolves the
 * .incbin paths relative to the repository root, where make runs. */
.global usermode_test_elf_start
.global usermode_test_elf_end
usermode_test_elf_start:
    .incbin "build/userland/usermode_test.elf"
usermode_test_elf_end:

.global fault_kernel_elf_start
.global fault_kernel_elf_end
fault_kernel_elf_start:
    .incbin "build/userland/fault_kernel.elf"
fault_kernel_elf_end:

.global fault_null_elf_start
.global fault_null_elf_end
fault_null_elf_start:
    .incbin "build/userland/fault_null.elf"
fault_null_elf_end:

.global fault_write_elf_start
.global fault_write_elf_end
fault_write_elf_start:
    .incbin "build/userland/fault_write.elf"
fault_write_elf_end:

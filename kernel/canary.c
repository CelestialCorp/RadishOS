/*
 * Host-side freestanding compiler/linker canary.
 * This is intentionally separate from the Limine-bootable kernel.
 */
void kernel_main(void)
{
    for (;;) {
        __asm__ volatile ("hlt");
    }
}

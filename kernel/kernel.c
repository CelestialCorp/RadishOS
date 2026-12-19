/*
 * Minimal freestanding kernel canary.
 *
 * This image validates the compiler/linker pipeline only. It is not yet a
 * Limine boot target and must not be launched directly by the host.
 */
void kernel_main(void)
{
    for (;;) {
        __asm__ volatile ("hlt");
    }
}

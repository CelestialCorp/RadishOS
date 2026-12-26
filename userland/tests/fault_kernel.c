#include <radish.h>

/* M5 isolation probe: reading a kernel-half address from ring 3 must
 * fault and terminate this process with reason FAULT and
 * fault_detail == the touched address. Reaching exit means failure. */
int main(void)
{
    volatile uint64_t *kernel_window =
        (volatile uint64_t *)(uintptr_t)0xffffffff80000000ull;
    uint64_t value = *kernel_window;
    return (int)(value & 0x7fffffff);
}

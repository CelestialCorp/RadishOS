#include <radish.h>

/* M5 null-pointer probe: reading address 0 from ring 3 faults (the
 * page is not mapped) and terminates this process. */
int main(void)
{
    volatile uint64_t *null_pointer = (volatile uint64_t *)(uintptr_t)0u;
    uint64_t value = *null_pointer;
    return (int)(value & 0x7fffffff);
}

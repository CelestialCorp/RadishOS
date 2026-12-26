#include <stdint.h>

int main(void)
{
    *(volatile uint64_t *)(uintptr_t)0xffffffff80000000ull = 1u;
    return 1;
}

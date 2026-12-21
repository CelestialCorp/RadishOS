#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "memory.h"
#include "string.h"

int main(void)
{
    char buffer[8] = {0};
    assert(kstrlen("") == 0);
    assert(kstrlen("radish") == 6);
    assert(kstrcmp("radish", "radish") == 0);
    assert(kstrcmp("radish", "radishos") < 0);
    assert(kstrcmp("radishos", "radish") > 0);

    kmemset(buffer, 'x', sizeof(buffer));
    assert(buffer[0] == 'x' && buffer[7] == 'x');
    kmemcpy(buffer, "kernel", 7);
    assert(kstrcmp(buffer, "kernel") == 0);
    assert(kmemcmp("abc", "abc", 3) == 0);
    assert(kmemcmp("abc", "abd", 3) < 0);

    puts("libk host tests: PASS");
    return 0;
}

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#define CHECK(condition) do { if (!(condition)) { fprintf(stderr, "CHECK failed: %s:%d: %s\n", __FILE__, __LINE__, #condition); return 1; } } while (0)

#include "format.h"
#include "memory.h"
#include "string.h"

int main(void)
{
    char buffer[8] = {0};
    CHECK(kstrlen("") == 0);
    CHECK(kstrlen("radish") == 6);
    CHECK(kstrcmp("radish", "radish") == 0);
    CHECK(kstrcmp("radish", "radishos") < 0);
    CHECK(kstrcmp("radishos", "radish") > 0);

    kmemset(buffer, 'x', sizeof(buffer));
    CHECK(buffer[0] == 'x' && buffer[7] == 'x');
    kmemcpy(buffer, "kernel", 7);
    CHECK(kstrcmp(buffer, "kernel") == 0);
    CHECK(kmemcmp("abc", "abc", 3) == 0);
    CHECK(kmemcmp("abc", "abd", 3) < 0);

    char number[21];
    CHECK(ku64_to_string(0, 10u, number, sizeof(number)));
    CHECK(kstrcmp(number, "0") == 0);
    CHECK(ku64_to_string(18446744073709551615ULL, 10u, number, sizeof(number)));
    CHECK(kstrcmp(number, "18446744073709551615") == 0);
    CHECK(ku64_to_string(0xabcdefu, 16u, number, sizeof(number)));
    CHECK(kstrcmp(number, "abcdef") == 0);
    CHECK(!ku64_to_string(123u, 10u, number, 2u));
    CHECK(!ku64_to_string(123u, 8u, number, sizeof(number)));
    CHECK(!ku64_to_string(123u, 10u, 0, sizeof(number)));

    puts("libk host tests: PASS");
    return 0;
}

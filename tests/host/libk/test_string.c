#include "test.h"
#include "string.h"

int main(void)
{
    TEST_CHECK(kstrlen("") == 0);
    TEST_CHECK(kstrlen("radish") == 6);
    TEST_CHECK(kstrcmp("", "") == 0);
    TEST_CHECK(kstrcmp("radish", "radish") == 0);
    TEST_CHECK(kstrcmp("radish", "radishos") < 0);
    TEST_CHECK(kstrcmp("radishos", "radish") > 0);
    TEST_CHECK(kstrcmp("a", "b") < 0);
    TEST_CHECK(kstrcmp("b", "a") > 0);
    puts("libk string tests: PASS");
    return 0;
}

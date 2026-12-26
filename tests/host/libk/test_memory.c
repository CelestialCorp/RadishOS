#include "test.h"
#include "memory.h"

int main(void)
{
    unsigned char buffer[16] = {0};
    unsigned char zero[16] = {0};

    TEST_CHECK(kmemset(buffer, 0xA5, sizeof(buffer)) == buffer);
    for (size_t i = 0; i < sizeof(buffer); ++i)
        TEST_CHECK(buffer[i] == 0xA5);

    TEST_CHECK(kmemset(buffer, 0, sizeof(buffer)) == buffer);
    TEST_CHECK(kmemcmp(buffer, zero, sizeof(buffer)) == 0);
    TEST_CHECK(kmemcpy(buffer, "kernel", 7) == buffer);
    TEST_CHECK(kmemcmp(buffer, "kernel", 7) == 0);
    TEST_CHECK(kmemcmp("abc", "abc", 3) == 0);
    TEST_CHECK(kmemcmp("abc", "abd", 3) < 0);
    TEST_CHECK(kmemcmp("abd", "abc", 3) > 0);
    puts("libk memory tests: PASS");
    return 0;
}

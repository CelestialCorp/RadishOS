#include "test.h"
#include "format.h"
#include "string.h"
#include <stdint.h>

int main(void)
{
    char buffer[21];

    TEST_CHECK(ku64_to_string(0, 10, buffer, sizeof(buffer)));
    TEST_CHECK(kstrcmp(buffer, "0") == 0);
    TEST_CHECK(ku64_to_string(18446744073709551615ULL, 10,
                              buffer, sizeof(buffer)));
    TEST_CHECK(kstrcmp(buffer, "18446744073709551615") == 0);
    TEST_CHECK(ku64_to_string(0xdeadbeefULL, 16, buffer, sizeof(buffer)));
    TEST_CHECK(kstrcmp(buffer, "deadbeef") == 0);
    TEST_CHECK(!ku64_to_string(1, 8, buffer, sizeof(buffer)));
    TEST_CHECK(!ku64_to_string(12345, 10, buffer, 3));
    TEST_CHECK(!ku64_to_string(1, 10, 0, sizeof(buffer)));

    puts("libk format tests: PASS");
    return 0;
}

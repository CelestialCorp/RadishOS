#ifndef RADISHOS_TESTS_KERNEL_TEST_H
#define RADISHOS_TESTS_KERNEL_TEST_H

#include <stdint.h>

#if defined(__GNUC__) || defined(__clang__)
#define KTEST_NORETURN __attribute__((noreturn))
#else
#define KTEST_NORETURN
#endif

KTEST_NORETURN void kernel_test_exit(uint32_t code);\nvoid kernel_test_serial_pass(void);\nvoid kernel_test_serial_fail_injected(void);\nvoid kernel_test_serial_fail(void);\n\nKTEST_NORETURN void kernel_test_pass(void);
KTEST_NORETURN void kernel_test_fail_injected(void);
KTEST_NORETURN void kernel_test_fail(uint32_t code);

#endif

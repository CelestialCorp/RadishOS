#ifndef RADISHOS_LIBK_ASSERT_H
#define RADISHOS_LIBK_ASSERT_H

__attribute__((noreturn)) void kassert_fail(const char *expression,
                                             const char *file,
                                             unsigned int line);
#define KASSERT(expr) ((expr) ? (void)0 : kassert_fail(#expr, __FILE__, __LINE__))

#endif

#ifndef RADISHOS_X86_64_USER_H
#define RADISHOS_X86_64_USER_H

#include <stdint.h>

/* Transfer control to ring 3 with a minimal IRET frame: user CS/SS
 * from the GDT (0x33/0x2B), RFLAGS with IF set. Never returns. */
void x86_enter_user(uint64_t entry, uint64_t user_stack)
    __attribute__((noreturn));

#endif /* RADISHOS_X86_64_USER_H */

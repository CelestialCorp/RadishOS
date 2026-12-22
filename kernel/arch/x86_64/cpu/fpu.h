#ifndef RADISHOS_X86_64_FPU_H
#define RADISHOS_X86_64_FPU_H
#include <stdbool.h>
#include <stddef.h>
bool x86_fpu_init(void);
bool x86_fpu_is_initialized(void);
void x86_fpu_state_init(void *state);
void x86_fpu_save(void *state);
void x86_fpu_restore(const void *state);
#define X86_FPU_STATE_SIZE 512u
#define X86_FPU_STATE_ALIGNMENT 16u
#endif

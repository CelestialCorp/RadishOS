#ifndef RADISHOS_X86_64_GDT_H
#define RADISHOS_X86_64_GDT_H
#include <stdbool.h>
#include <stdint.h>
/* Ring-3 selectors (M5): index 5 = user data, index 6 = user code.
 * SYSRET derives them from STAR[63:48]+8 / +16, so this order is ABI. */
#define X86_GDT_USER_DATA 0x2bu
#define X86_GDT_USER_CODE 0x33u
void x86_gdt_init(void);
bool x86_gdt_verify(void);
/* M5: are the ring-3 descriptors present with DPL3? */
bool x86_gdt_user_segments_ok(void);
#endif

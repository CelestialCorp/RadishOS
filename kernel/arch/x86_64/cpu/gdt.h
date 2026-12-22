#ifndef RADISHOS_X86_64_GDT_H
#define RADISHOS_X86_64_GDT_H
#include <stdbool.h>
void x86_gdt_init(void);
bool x86_gdt_verify(void);
#endif

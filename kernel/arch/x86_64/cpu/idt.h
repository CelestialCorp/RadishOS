#ifndef RADISHOS_X86_64_IDT_H
#define RADISHOS_X86_64_IDT_H
#include <stdint.h>
#include <stdbool.h>
void x86_idt_init(void);
bool x86_idt_verify(void);
#endif

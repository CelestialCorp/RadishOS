#ifndef RADISHOS_X86_64_PIC_H
#define RADISHOS_X86_64_PIC_H
#include <stdint.h>
#include <stdbool.h>
void x86_pic_init_masked(void);
bool x86_pic_is_fully_masked(void);
void x86_pic_set_mask(uint8_t irq, int masked);
void x86_pic_mask_all(void);
void x86_pic_eoi(uint8_t irq);
#endif

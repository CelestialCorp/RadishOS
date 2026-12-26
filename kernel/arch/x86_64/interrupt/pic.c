#include "pic.h"
#define PIC1_CMD 0x20u
#define PIC1_DATA 0x21u
#define PIC2_CMD 0xa0u
#define PIC2_DATA 0xa1u
static void outb(uint16_t p,uint8_t v) { __asm__ volatile("outb %0,%1"::"a"(v),"Nd"(p)); }
static uint8_t inb(uint16_t p) { uint8_t v; __asm__ volatile("inb %1,%0":"=a"(v):"Nd"(p)); return v; }
static void wait_io(void) { outb(0x80u,0); }
bool x86_pic_is_fully_masked(void)
{
    return inb(PIC1_DATA)==0xffu && inb(PIC2_DATA)==0xffu;
}
void x86_pic_mask_all(void) { outb(PIC1_DATA,0xffu); outb(PIC2_DATA,0xffu); }
void x86_pic_init_masked(void)
{
    outb(PIC1_CMD,0x11u); wait_io(); outb(PIC2_CMD,0x11u); wait_io();
    outb(PIC1_DATA,0x20u); wait_io(); outb(PIC2_DATA,0x28u); wait_io();
    outb(PIC1_DATA,0x04u); wait_io(); outb(PIC2_DATA,0x02u); wait_io();
    outb(PIC1_DATA,0x01u); wait_io(); outb(PIC2_DATA,0x01u); wait_io();
    x86_pic_mask_all();
}
void x86_pic_set_mask(uint8_t irq,int masked)
{
    if(irq>=16u) return;
    uint16_t port=irq<8u?PIC1_DATA:PIC2_DATA;
    uint8_t bit=(uint8_t)(irq&7u), value=inb(port);
    value=masked?(uint8_t)(value|(uint8_t)(1u<<bit)):(uint8_t)(value&(uint8_t)~(1u<<bit));
    outb(port,value);
}
void x86_pic_eoi(uint8_t irq)
{
    if(irq>=8u) outb(PIC2_CMD,0x20u);
    outb(PIC1_CMD,0x20u);
}

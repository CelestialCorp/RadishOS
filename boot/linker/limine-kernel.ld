OUTPUT_FORMAT(elf64-x86-64)
OUTPUT_ARCH(i386:x86-64)
ENTRY(_start)

KERNEL_VMA = 0xffffffff80000000;
KERNEL_LMA = 0x00100000;

PHDRS
{
    text   PT_LOAD FLAGS(5);
    rodata PT_LOAD FLAGS(4);
    data   PT_LOAD FLAGS(6);
}

SECTIONS
{
    . = KERNEL_VMA;
    _kernel_start = .;

    .text : AT(KERNEL_LMA)
    {
        _text_start = .;
        KEEP(*(.text.boot))
        *(.text .text.*)
        _text_end = .;
    } :text

    . = ALIGN(0x1000);
    .limine_requests : AT(KERNEL_LMA + (ADDR(.limine_requests) - KERNEL_VMA))
    {
        KEEP(*(.limine_requests_start))
        KEEP(*(.limine_requests))
        KEEP(*(.limine_requests_end))
    } :rodata

    . = ALIGN(0x1000);
    .rodata : AT(KERNEL_LMA + (ADDR(.rodata) - KERNEL_VMA))
    {
        _rodata_start = .;
        *(.rodata .rodata.*)
        _rodata_end = .;
    } :rodata

    . = ALIGN(0x1000);
    .data : AT(KERNEL_LMA + (ADDR(.data) - KERNEL_VMA))
    {
        _data_start = .;
        *(.data .data.*)
        _data_end = .;
    } :data

    . = ALIGN(0x1000);
    .bss (NOLOAD) : AT(KERNEL_LMA + (ADDR(.bss) - KERNEL_VMA))
    {
        _bss_start = .;
        *(COMMON)
        *(.bss .bss.*)
        _bss_end = .;
    } :data

    _kernel_end = .;

    /DISCARD/ :
    {
        *(.comment)
        *(.eh_frame .eh_frame.*)
        *(.note .note.*)
    }
}

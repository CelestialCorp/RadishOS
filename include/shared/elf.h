#ifndef RADISHOS_SHARED_ELF_H
#define RADISHOS_SHARED_ELF_H

/* ELF64 structures shared by the kernel loader and userland tooling.
 * Layout follows the System V ELF64 specification; all fields are
 * fixed width so the header is ABI-stable. */

#include <stdint.h>

#define RADISH_ELF_MAGIC0 0x7fu
#define RADISH_ELF_MAGIC1 'E'
#define RADISH_ELF_MAGIC2 'L'
#define RADISH_ELF_MAGIC3 'F'
#define RADISH_ELF_CLASS64 2u
#define RADISH_ELF_DATA2LSB 1u
#define RADISH_ELF_VERSION_CURRENT 1u
#define RADISH_ELF_OSABI_SYSV 0u
#define RADISH_ELF_TYPE_EXEC 2u
#define RADISH_ELF_MACHINE_X86_64 62u

#define RADISH_ELF_PHNUM_MAX 64u
#define RADISH_ELF_PHDR_NULL 0u
#define RADISH_ELF_PHDR_LOAD 1u
#define RADISH_ELF_PHDR_INTERP 3u
#define RADISH_ELF_PHDR_DYNAMIC 2u
#define RADISH_ELF_PHDR_NOTE 4u
#define RADISH_ELF_PHDR_PHDR 6u
#define RADISH_ELF_PHDR_TLS 7u
#define RADISH_ELF_PHDR_GNU_EH_FRAME 0x6474e550u
#define RADISH_ELF_PHDR_GNU_STACK 0x6474e551u
#define RADISH_ELF_PHDR_GNU_RELRO 0x6474e552u
#define RADISH_ELF_PHDR_GNU_PROPERTY 0x6474e553u

#define RADISH_ELF_PF_X 0x1u
#define RADISH_ELF_PF_W 0x2u
#define RADISH_ELF_PF_R 0x4u

#define RADISH_ELF_EHDR_SIZE 64u
#define RADISH_ELF_PHDR_SIZE 56u

typedef struct radish_elf_ehdr {
    uint8_t e_ident[16];
    uint16_t e_type;
    uint16_t e_machine;
    uint32_t e_version;
    uint64_t e_entry;
    uint64_t e_phoff;
    uint64_t e_shoff;
    uint32_t e_flags;
    uint16_t e_ehsize;
    uint16_t e_phentsize;
    uint16_t e_phnum;
    uint16_t e_shentsize;
    uint16_t e_shnum;
    uint16_t e_shstrndx;
} radish_elf_ehdr_t;

typedef struct radish_elf_phdr {
    uint32_t p_type;
    uint32_t p_flags;
    uint64_t p_offset;
    uint64_t p_vaddr;
    uint64_t p_paddr;
    uint64_t p_filesz;
    uint64_t p_memsz;
    uint64_t p_align;
} radish_elf_phdr_t;

#define RADISH_ABI_STATIC_ASSERT_LOCAL(cond, name) \
    typedef char radish_elf_static_assert_##name[(cond) ? 1 : -1]

RADISH_ABI_STATIC_ASSERT_LOCAL(sizeof(radish_elf_ehdr_t) == RADISH_ELF_EHDR_SIZE,
                               ehdr);
RADISH_ABI_STATIC_ASSERT_LOCAL(sizeof(radish_elf_phdr_t) == RADISH_ELF_PHDR_SIZE,
                               phdr);

#endif /* RADISHOS_SHARED_ELF_H */

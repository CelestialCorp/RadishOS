#include "elf.h"
#include "mm/pmm.h"
#include "arch/x86_64/memory/hhdm.h"
#include "arch/x86_64/memory/paging.h"
#include "proc/sync.h"
#include <kernel/limits.h>
#include <shared/elf.h>

#include "debug/log.h"
#include "panic.h"
#include "debug/format.h"

/* Structured rejection log: every failure path reports a stable code
 * so malformed-image refusals are observable in test logs. */
static bool elf_reject(uint64_t code)
{
    log_error("RADISHOS:M5:ELF:REJECT code=");
    kprint_u64(code);
    log_write("\n");
    return false;
}

#define USER_HALF_LIMIT UINT64_C(0x0000800000000000)
#define ELF_MAX_IMAGE_BYTES (64ull * 1024ull * 1024ull)

static void read_struct(void *destination, const void *source, size_t size)
{
    const uint8_t *in = (const uint8_t *)source;
    uint8_t *out = (uint8_t *)destination;
    for (size_t i = 0; i < size; ++i) out[i] = in[i];
}

typedef struct load_segment {
    uint64_t vaddr;
    uint64_t memsz;
    uint32_t flags;
    bool executable;
} load_segment_t;

static bool ranges_overlap(uint64_t a_start, uint64_t a_end, uint64_t b_start,
                           uint64_t b_end)
{
    return a_start < b_end && b_start < a_end;
}

static void unwind_pages(process_t *process, uint32_t tracked_before)
{
    irq_flags_t irq = irq_save();
    while (process->page_count > tracked_before) {
        --process->page_count;
        uint64_t virtual_address = process->page_virt[process->page_count];
        uint64_t physical = 0;
        if (!address_space_unmap_user_page(process->space, virtual_address, &physical) ||
            physical != process->page_phys[process->page_count])
            kernel_panic("ELF rollback page ownership mismatch");
        if (!pmm_free_page(physical)) kernel_panic("ELF rollback PMM free failed");
    }
    irq_restore(irq);
}

bool process_load_elf(process_t *process, const void *image, size_t size,
                      uint64_t *entry_out)
{
    if (process == 0 || process->space == 0 || image == 0 || entry_out == 0 ||
        size < RADISH_ELF_EHDR_SIZE)
        return elf_reject(1u);
    radish_elf_ehdr_t header;
    read_struct(&header, image, sizeof(header));
    if (header.e_ident[0] != RADISH_ELF_MAGIC0 ||
        header.e_ident[1] != RADISH_ELF_MAGIC1 ||
        header.e_ident[2] != RADISH_ELF_MAGIC2 ||
        header.e_ident[3] != RADISH_ELF_MAGIC3)
        return elf_reject(2u);
    if (header.e_ident[4] != RADISH_ELF_CLASS64 ||
        header.e_ident[5] != RADISH_ELF_DATA2LSB ||
        header.e_ident[6] != RADISH_ELF_VERSION_CURRENT)
        return elf_reject(3u);
    if (header.e_ident[7] != RADISH_ELF_OSABI_SYSV) return elf_reject(16u);
    for (uint32_t i = 8u; i < sizeof(header.e_ident); ++i)
        if (header.e_ident[i] != 0u) return elf_reject(31u);
    if (header.e_type != RADISH_ELF_TYPE_EXEC ||
        header.e_machine != RADISH_ELF_MACHINE_X86_64 ||
        header.e_version != RADISH_ELF_VERSION_CURRENT ||
        header.e_flags != 0u || header.e_ehsize != RADISH_ELF_EHDR_SIZE ||
        header.e_phentsize != RADISH_ELF_PHDR_SIZE)
        return elf_reject(4u);
    if (header.e_phnum == 0u || header.e_phnum > RADISH_ELF_PHNUM_MAX)
        return elf_reject(5u);
    if (header.e_phoff > size) return elf_reject(17u);
    if ((size - header.e_phoff) / RADISH_ELF_PHDR_SIZE < header.e_phnum)
        return elf_reject(6u);
    if (header.e_entry == 0 || header.e_entry >= USER_HALF_LIMIT) return elf_reject(18u);

    load_segment_t segments[RADISH_ELF_PHNUM_MAX];
    uint32_t segment_count = 0;
    uint64_t image_page_bytes = 0;
    /* Pass 1: validate every program header before mapping anything. */
    for (uint16_t i = 0; i < header.e_phnum; ++i) {
        size_t offset = (size_t)(header.e_phoff + (uint64_t)i * RADISH_ELF_PHDR_SIZE);
        radish_elf_phdr_t phdr;
        read_struct(&phdr, (const uint8_t *)image + offset, sizeof(phdr));
        if (phdr.p_type == RADISH_ELF_PHDR_NULL ||
            phdr.p_type == RADISH_ELF_PHDR_NOTE ||
            phdr.p_type == RADISH_ELF_PHDR_PHDR ||
            phdr.p_type == RADISH_ELF_PHDR_GNU_EH_FRAME ||
            phdr.p_type == RADISH_ELF_PHDR_GNU_RELRO ||
            phdr.p_type == RADISH_ELF_PHDR_GNU_PROPERTY)
            continue;
        if (phdr.p_type == RADISH_ELF_PHDR_GNU_STACK) {
            if ((phdr.p_flags & ~(RADISH_ELF_PF_R | RADISH_ELF_PF_W |
                                  RADISH_ELF_PF_X)) != 0u)
                return elf_reject(32u);
            if ((phdr.p_flags & RADISH_ELF_PF_X) != 0u) return elf_reject(34u);
            continue;
        }
        if (phdr.p_type != RADISH_ELF_PHDR_LOAD) return elf_reject(33u);
        if ((phdr.p_flags & ~(RADISH_ELF_PF_R | RADISH_ELF_PF_W |
                              RADISH_ELF_PF_X)) != 0u)
            return elf_reject(32u);
        if ((phdr.p_flags & (RADISH_ELF_PF_W | RADISH_ELF_PF_X)) ==
            (RADISH_ELF_PF_W | RADISH_ELF_PF_X))
            return elf_reject(35u);
        if (phdr.p_filesz > phdr.p_memsz) return elf_reject(19u);
        if (phdr.p_offset > size || phdr.p_filesz > size - phdr.p_offset) return elf_reject(20u);
        /* ELF congruence: vaddr and offset must be congruent modulo
         * the page size; vaddr itself need not be page aligned. Distinct
         * PT_LOAD segments are checked below for page-level overlap. */
        if (((phdr.p_vaddr - phdr.p_offset) & (KERNEL_PAGE_SIZE - 1u)) != 0u)
            return elf_reject(7u);
        if (phdr.p_align > 1u &&
            (((phdr.p_align & (phdr.p_align - 1u)) != 0u) ||
             ((phdr.p_vaddr - phdr.p_offset) & (phdr.p_align - 1u)) != 0u))
            return elf_reject(7u);
        if (phdr.p_vaddr < 0x10000u) return elf_reject(22u); /* NULL guard */
        if (phdr.p_vaddr >= USER_HALF_LIMIT) return elf_reject(23u);
        if (phdr.p_memsz == 0u) continue;
        if (phdr.p_vaddr > UINT64_MAX - phdr.p_memsz) return elf_reject(24u);
        uint64_t end = phdr.p_vaddr + phdr.p_memsz;
        if (end > USER_HALF_LIMIT || end <= phdr.p_vaddr) return elf_reject(25u);
        if (segment_count >= RADISH_ELF_PHNUM_MAX) return elf_reject(26u);
        /* Distinct PT_LOAD segments may not share a page. Otherwise
         * the first segment's page permissions would silently govern
         * the second segment (for example RX hiding a later RW range).
         * Reject page-level overlap before creating any mapping. */
        uint64_t page_start = phdr.p_vaddr & ~(uint64_t)(KERNEL_PAGE_SIZE - 1u);
        uint64_t page_end = (end + (KERNEL_PAGE_SIZE - 1u)) &
                            ~(uint64_t)(KERNEL_PAGE_SIZE - 1u);
        uint64_t page_bytes = page_end - page_start;
        if (page_bytes > ELF_MAX_IMAGE_BYTES - image_page_bytes)
            return elf_reject(30u);
        image_page_bytes += page_bytes;
        for (uint32_t j = 0; j < segment_count; ++j) {
            uint64_t previous_end = segments[j].vaddr + segments[j].memsz;
            uint64_t previous_page_start =
                segments[j].vaddr & ~(uint64_t)(KERNEL_PAGE_SIZE - 1u);
            uint64_t previous_page_end =
                (previous_end + (KERNEL_PAGE_SIZE - 1u)) &
                ~(uint64_t)(KERNEL_PAGE_SIZE - 1u);
            if (ranges_overlap(page_start, page_end, previous_page_start,
                               previous_page_end))
                return elf_reject(8u);
        }
        segments[segment_count].vaddr = phdr.p_vaddr;
        segments[segment_count].memsz = phdr.p_memsz;
        segments[segment_count].flags = phdr.p_flags;
        segments[segment_count].executable =
            (phdr.p_flags & RADISH_ELF_PF_X) != 0u;
        ++segment_count;
    }
    if (segment_count == 0u) return elf_reject(27u);
    /* The entry point must live inside an executable segment. */
    bool entry_ok = false;
    for (uint32_t i = 0; i < segment_count; ++i) {
        if (segments[i].executable &&
            header.e_entry >= segments[i].vaddr &&
            header.e_entry < segments[i].vaddr + segments[i].memsz) {
            entry_ok = true;
            break;
        }
    }
    if (!entry_ok) return elf_reject(28u);

    uint32_t tracked_before = process->page_count;
    bool nx_supported = x86_paging_nx_supported();
    /* Pass 2: map and copy. */
    for (uint16_t i = 0; i < header.e_phnum; ++i) {
        size_t offset = (size_t)(header.e_phoff + (uint64_t)i * RADISH_ELF_PHDR_SIZE);
        radish_elf_phdr_t phdr;
        read_struct(&phdr, (const uint8_t *)image + offset, sizeof(phdr));
        if (phdr.p_type != RADISH_ELF_PHDR_LOAD || phdr.p_memsz == 0u) continue;
        uint64_t page_start = phdr.p_vaddr & ~(uint64_t)(KERNEL_PAGE_SIZE - 1u);
        uint64_t page_end = (phdr.p_vaddr + phdr.p_memsz + (KERNEL_PAGE_SIZE - 1u)) &
                            ~(uint64_t)(KERNEL_PAGE_SIZE - 1u);
        uint64_t x86_flags = X86_PAGE_USER;
        if ((phdr.p_flags & RADISH_ELF_PF_W) != 0u) x86_flags |= X86_PAGE_WRITE;
        if ((phdr.p_flags & RADISH_ELF_PF_X) == 0u && nx_supported)
            x86_flags |= X86_PAGE_NO_EXECUTE;
        for (uint64_t page = page_start; page < page_end; page += KERNEL_PAGE_SIZE) {
            /* Page overlap between load segments was rejected in pass 1;
             * any mapping already present here belongs to the process
             * before this ELF load and is therefore a collision. */
            uint64_t existing = 0, existing_flags = 0;
            if (address_space_translate(process->space, page, &existing,
                                        &existing_flags)) {
                unwind_pages(process, tracked_before);
                return elf_reject(9u);
            }
            uint64_t physical = pmm_alloc_page();
            if (physical == 0) {
                unwind_pages(process, tracked_before);
                return elf_reject(10u);
            }
            uint8_t *destination = (uint8_t *)x86_hhdm_phys_to_virt(physical);
            if (destination == 0) {
                (void)pmm_free_page(physical);
                unwind_pages(process, tracked_before);
                return elf_reject(11u);
            }
            for (uint32_t b = 0; b < KERNEL_PAGE_SIZE; ++b) destination[b] = 0;
            if (!address_space_map_user_page(process->space, page, physical, x86_flags)) {
                (void)pmm_free_page(physical);
                unwind_pages(process, tracked_before);
                return elf_reject(12u);
            }
            if (!process_track_page(process, page, physical)) {
                uint64_t mapped_physical = 0;
                (void)address_space_unmap_user_page(process->space, page,
                                                    &mapped_physical);
                (void)pmm_free_page(physical);
                unwind_pages(process, tracked_before);
                return elf_reject(13u);
            }
        }
        /* Copy file contents into the freshly mapped pages. */
        uint64_t file_cursor = 0;
        while (file_cursor < phdr.p_filesz) {
            uint64_t virtual_address = phdr.p_vaddr + file_cursor;
            uint64_t page = virtual_address & ~(uint64_t)(KERNEL_PAGE_SIZE - 1u);
            uint64_t in_page = virtual_address - page;
            uint64_t chunk = KERNEL_PAGE_SIZE - in_page;
            if (chunk > phdr.p_filesz - file_cursor) chunk = phdr.p_filesz - file_cursor;
            uint64_t physical = 0, page_flags = 0;
            if (!address_space_translate(process->space, page, &physical, &page_flags)) {
                unwind_pages(process, tracked_before);
                return elf_reject(14u);
            }
            uint8_t *destination = (uint8_t *)x86_hhdm_phys_to_virt(physical);
            const uint8_t *source =
                (const uint8_t *)image + phdr.p_offset + file_cursor;
            if (destination == 0) {
                unwind_pages(process, tracked_before);
                return elf_reject(15u);
            }
            for (uint64_t b = 0; b < chunk; ++b) destination[in_page + b] = source[b];
            file_cursor += chunk;
        }
    }
    *entry_out = header.e_entry;
    return true;
}

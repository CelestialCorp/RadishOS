#include <stdbool.h>
#include <stdint.h>
#include "arch/x86_64/cpu/gdt.h"
#include "arch/x86_64/cpu/syscall.h"
#include "arch/x86_64/memory/paging.h"
#include "debug/serial.h"
#include "ipc/endpoint.h"
#include "mm/address_space.h"
#include "mm/pmm.h"
#include "proc/elf.h"
#include "proc/process.h"
#include "proc/scheduler.h"
#include "proc/sync.h"
#include "test.h"
#include "usermode_images.h"
#include <abi/capability.h>
#include <abi/syscall.h>
#include <shared/elf.h>

/* M5a/M5b acceptance: ring-3 entry, user paging isolation, uaccess
 * semantics, ELF loading and the syscall surface. The ring-3 programs
 * are embedded by tests/kernel/usermode_images.S. */

static void run_elf_test(const uint8_t *start, const uint8_t *end,
                         const char *marker, int64_t expected_code,
                         process_reason_t expected_reason,
                         uint64_t expected_detail, bool check_detail)
{
    size_t size = (size_t)(end - start);
    process_t *process = process_create_user();
    if (process == 0) kernel_test_fail(0x60u);
    uint64_t entry = 0;
    if (!process_load_elf(process, start, size, &entry)) kernel_test_fail(0x61u);
    /* Stack: 16 pages ending at RADISH_USER_STACK_TOP. */
    uint64_t stack_base = process_map_anonymous(
        process, RADISH_USER_STACK_TOP - RADISH_USER_STACK_SIZE,
        (uint32_t)(RADISH_USER_STACK_SIZE / 4096u),
        RADISH_MEM_READ | RADISH_MEM_WRITE);
    if (stack_base != RADISH_USER_STACK_TOP - RADISH_USER_STACK_SIZE)
        kernel_test_fail(0x62u);
    if (!process_set_image(process, entry, RADISH_USER_STACK_TOP))
        kernel_test_fail(0x63u);
    if (!process_start(process)) kernel_test_fail(0x64u);
    int64_t exit_code = 0;
    process_reason_t reason = PROCESS_REASON_NONE;
    if (!process_wait_exit(process, &exit_code, &reason)) kernel_test_fail(0x65u);
    if (exit_code != expected_code) kernel_test_fail(0x66u);
    if (reason != expected_reason) kernel_test_fail(0x67u);
    if (check_detail && process->fault_detail != expected_detail)
        kernel_test_fail(0x68u);
    if (!process_destroy(process)) kernel_test_fail(0x69u);
    serial_write(marker);
}

static void build_minimal_elf(uint8_t *bytes, size_t size)
{
    for (size_t i = 0; i < size; ++i) bytes[i] = 0;
    radish_elf_ehdr_t *header = (radish_elf_ehdr_t *)(void *)bytes;
    header->e_ident[0] = RADISH_ELF_MAGIC0;
    header->e_ident[1] = RADISH_ELF_MAGIC1;
    header->e_ident[2] = RADISH_ELF_MAGIC2;
    header->e_ident[3] = RADISH_ELF_MAGIC3;
    header->e_ident[4] = RADISH_ELF_CLASS64;
    header->e_ident[5] = RADISH_ELF_DATA2LSB;
    header->e_ident[6] = RADISH_ELF_VERSION_CURRENT;
    header->e_ident[7] = RADISH_ELF_OSABI_SYSV;
    header->e_type = RADISH_ELF_TYPE_EXEC;
    header->e_machine = RADISH_ELF_MACHINE_X86_64;
    header->e_version = RADISH_ELF_VERSION_CURRENT;
    header->e_entry = 0x400000u;
    header->e_phoff = RADISH_ELF_EHDR_SIZE;
    header->e_ehsize = RADISH_ELF_EHDR_SIZE;
    header->e_phentsize = RADISH_ELF_PHDR_SIZE;
    header->e_phnum = 1u;
    radish_elf_phdr_t *program =
        (radish_elf_phdr_t *)(void *)(bytes + RADISH_ELF_EHDR_SIZE);
    program->p_type = RADISH_ELF_PHDR_LOAD;
    program->p_flags = RADISH_ELF_PF_R | RADISH_ELF_PF_X;
    program->p_offset = 0x1000u;
    program->p_vaddr = 0x400000u;
    program->p_filesz = 1u;
    program->p_memsz = 1u;
    program->p_align = 0x1000u;
    bytes[0x1000u] = 0xc3u;
}

static void expect_elf_reject(process_t *process, const uint8_t *image,
                              size_t size, uint32_t code)
{
    uint64_t entry = 0;
    if (process_load_elf(process, image, size, &entry))
        kernel_test_fail(code);
    if (process->page_count != 0u) kernel_test_fail(code + 1u);
}

static void test_unstarted_process_cleanup(void)
{
    process_t *process = process_create_user();
    if (process == 0) kernel_test_fail(0xa3u);
    uint64_t mapping = process_map_anonymous(process, RADISH_USER_MMAP_BASE, 1u,
                                             RADISH_MEM_READ | RADISH_MEM_WRITE);
    if (mapping != RADISH_USER_MMAP_BASE) kernel_test_fail(0xa4u);
    if (!process_destroy(process)) kernel_test_fail(0xa5u);
    serial_write("RADISHOS:M5:ABORT_CLEANUP:PASS\n");
}
static void test_elf_rejections(void)
{
    static union { uint64_t align; uint8_t bytes[8192]; } image;
    address_space_t space;
    if (!address_space_create(&space)) kernel_test_fail(0x90u);
    process_t process = {0};
    process.space = &space;
    radish_elf_ehdr_t *header = (radish_elf_ehdr_t *)(void *)image.bytes;
    radish_elf_phdr_t *program =
        (radish_elf_phdr_t *)(void *)(image.bytes + RADISH_ELF_EHDR_SIZE);

    build_minimal_elf(image.bytes, sizeof(image.bytes));
    image.bytes[0] = 0u; /* bad magic */
    expect_elf_reject(&process, image.bytes, sizeof(image.bytes), 0x92u);

    build_minimal_elf(image.bytes, sizeof(image.bytes));
    header->e_phoff = sizeof(image.bytes) - 1u; /* truncated table */
    expect_elf_reject(&process, image.bytes, sizeof(image.bytes), 0x94u);

    build_minimal_elf(image.bytes, sizeof(image.bytes));
    program->p_filesz = 2u; /* file bytes exceed memory bytes */
    expect_elf_reject(&process, image.bytes, sizeof(image.bytes), 0x96u);

    build_minimal_elf(image.bytes, sizeof(image.bytes));
    program->p_offset = sizeof(image.bytes) - 1u;
    program->p_filesz = 2u; /* segment outside image */
    program->p_memsz = 2u;
    expect_elf_reject(&process, image.bytes, sizeof(image.bytes), 0x98u);

    build_minimal_elf(image.bytes, sizeof(image.bytes));
    header->e_phnum = 2u;
    radish_elf_phdr_t *second = program + 1;
    second->p_type = RADISH_ELF_PHDR_LOAD;
    second->p_flags = RADISH_ELF_PF_R | RADISH_ELF_PF_W;
    second->p_offset = 0x1010u;
    second->p_vaddr = 0x400010u; /* byte-disjoint, same 4 KiB page */
    second->p_filesz = 1u;
    second->p_memsz = 16u;
    second->p_align = 0x1000u;
    program->p_memsz = 16u;
    expect_elf_reject(&process, image.bytes, sizeof(image.bytes), 0x9au);

    build_minimal_elf(image.bytes, sizeof(image.bytes));
    header->e_entry = 0x500000u; /* not inside an executable segment */
    expect_elf_reject(&process, image.bytes, sizeof(image.bytes), 0x9cu);

    build_minimal_elf(image.bytes, sizeof(image.bytes));
    program->p_type = RADISH_ELF_PHDR_NULL; /* no PT_LOAD */
    expect_elf_reject(&process, image.bytes, sizeof(image.bytes), 0x9eu);

    build_minimal_elf(image.bytes, sizeof(image.bytes));
    program->p_vaddr = 0x1000u; /* null guard */
    header->e_entry = 0x1000u;
    expect_elf_reject(&process, image.bytes, sizeof(image.bytes), 0xa0u);

    build_minimal_elf(image.bytes, sizeof(image.bytes));
    header->e_ident[8] = 1u; /* unsupported ABI padding */
    expect_elf_reject(&process, image.bytes, sizeof(image.bytes), 0xa6u);

    build_minimal_elf(image.bytes, sizeof(image.bytes));
    program->p_align = 3u; /* non-power-of-two alignment */
    expect_elf_reject(&process, image.bytes, sizeof(image.bytes), 0xa8u);

    build_minimal_elf(image.bytes, sizeof(image.bytes));
    program->p_flags |= 0x8u; /* unknown permission bit */
    expect_elf_reject(&process, image.bytes, sizeof(image.bytes), 0xaau);

    build_minimal_elf(image.bytes, sizeof(image.bytes));
    program->p_flags = RADISH_ELF_PF_R | RADISH_ELF_PF_W | RADISH_ELF_PF_X;
    expect_elf_reject(&process, image.bytes, sizeof(image.bytes), 0xb2u);

    build_minimal_elf(image.bytes, sizeof(image.bytes));
    program->p_type = RADISH_ELF_PHDR_DYNAMIC; /* dynamic loader unsupported */
    expect_elf_reject(&process, image.bytes, sizeof(image.bytes), 0xacu);

    build_minimal_elf(image.bytes, sizeof(image.bytes));
    program->p_type = RADISH_ELF_PHDR_GNU_STACK;
    program->p_flags = RADISH_ELF_PF_R | RADISH_ELF_PF_W | RADISH_ELF_PF_X;
    expect_elf_reject(&process, image.bytes, sizeof(image.bytes), 0xaeu);

    build_minimal_elf(image.bytes, sizeof(image.bytes));
    program->p_memsz = (64ull * 1024ull * 1024ull) + 1u;
    expect_elf_reject(&process, image.bytes, sizeof(image.bytes), 0xb0u);

    if (!address_space_destroy(&space)) kernel_test_fail(0xa2u);
    serial_write("RADISHOS:M5:ELF_REJECT:PASS\n");
}
static void test_user_paging_isolation(void)
{
    address_space_t space;
    if (!address_space_create(&space)) kernel_test_fail(0x6au);
    uint64_t physical = pmm_alloc_page();
    if (physical == 0) kernel_test_fail(0x6bu);
    /* User-half mapping with the USER flag succeeds. */
    if (!address_space_map_user_page(&space, RADISH_USER_MMAP_BASE, physical,
                                     X86_PAGE_USER | X86_PAGE_WRITE |
                                         X86_PAGE_NO_EXECUTE))
        kernel_test_fail(0x6cu);
    uint64_t translated = 0, flags = 0;
    if (!address_space_translate(&space, RADISH_USER_MMAP_BASE, &translated,
                                 &flags) ||
        translated != physical || (flags & X86_PAGE_USER) == 0)
        kernel_test_fail(0x6du);
    /* USER flag on the kernel half is rejected by policy. */
    if (address_space_map_user_page(&space, 0xffff800000000000ull, physical,
                                    X86_PAGE_USER))
        kernel_test_fail(0x6eu);
    if (x86_paging_map_in_root(space.root_virtual, 0xffffffff80000000ull,
                               physical, X86_PAGE_USER))
        kernel_test_fail(0x6fu);
    /* A supervisor-only page in the user half carries no USER bit. */
    if (!x86_paging_map_in_root(space.root_virtual, RADISH_USER_MMAP_BASE + 4096u,
                                physical, X86_PAGE_WRITE))
        kernel_test_fail(0x70u);
    if (!address_space_translate(&space, RADISH_USER_MMAP_BASE + 4096u,
                                 &translated, &flags) ||
        (flags & X86_PAGE_USER) != 0)
        kernel_test_fail(0x71u);
    uint64_t unmapped = 0;
    if (!address_space_unmap_user_page(&space, RADISH_USER_MMAP_BASE, &unmapped) ||
        unmapped != physical)
        kernel_test_fail(0x72u);
    if (!address_space_unmap_user_page(&space, RADISH_USER_MMAP_BASE + 4096u,
                                       &unmapped))
        kernel_test_fail(0x73u);
    if (!pmm_free_page(physical)) kernel_test_fail(0x74u);
    if (!address_space_destroy(&space)) kernel_test_fail(0x75u);
    serial_write("RADISHOS:M5:PAGING:PASS\n");
}

static void test_gdt_user_segments(void)
{
    if (!x86_gdt_user_segments_ok()) kernel_test_fail(0x76u);
    serial_write("RADISHOS:M5:GDT:PASS\n");
}

static void test_syscall_return_check(void)
{
    x86_interrupt_frame_t frame;
    for (unsigned i = 0; i < sizeof(frame) / 8u; ++i)
        ((uint64_t *)&frame)[i] = 0;
    frame.cs = X86_GDT_USER_CODE;
    frame.ss = X86_GDT_USER_DATA;
    frame.rip = RADISH_USER_IMAGE_BASE;
    frame.rsp = RADISH_USER_STACK_TOP;
    frame.rflags = 0x246u;
    if (!x86_syscall_return_check(&frame)) kernel_test_fail(0x77u);
    /* Sanitization forces IF, clears IOPL/TF/DF/AC. */
    if ((frame.rflags & (1ull << 9)) == 0 ||
        (frame.rflags & (3ull << 12)) != 0 ||
        (frame.rflags & (1ull << 10)) != 0 ||
        (frame.rflags & (1ull << 8)) != 0 ||
        (frame.rflags & (1ull << 18)) != 0 ||
        (frame.rflags & (1ull << 1)) == 0)
        kernel_test_fail(0x78u);
    frame.rip = 0;
    if (x86_syscall_return_check(&frame)) kernel_test_fail(0x79u);
    frame.rip = RADISH_USER_IMAGE_BASE;
    frame.rsp = 0x0000800000000000ull;
    if (x86_syscall_return_check(&frame)) kernel_test_fail(0x7au);
    frame.rsp = RADISH_USER_STACK_TOP + 1u;
    if (x86_syscall_return_check(&frame)) kernel_test_fail(0x7bu);
    frame.rsp = RADISH_USER_STACK_TOP;
    frame.cs = 0x08u;
    if (x86_syscall_return_check(&frame)) kernel_test_fail(0x7cu);
    frame.cs = X86_GDT_USER_CODE;
    frame.rip = 0xffffffff80000000ull;
    if (x86_syscall_return_check(&frame)) kernel_test_fail(0x7du);
    serial_write("RADISHOS:M5:SYSRET:PASS\n");
}

static void test_capability_units(void)
{
    endpoint_t *endpoint = endpoint_create();
    if (endpoint == 0) kernel_test_fail(0x7eu);
    cap_node_t *root = cap_node_create_root(
        &endpoint->object,
        RADISH_RIGHT_SEND | RADISH_RIGHT_RECV | RADISH_RIGHT_DELEGATE);
    if (root == 0) kernel_test_fail(0x7fu);
    cap_node_t *derived = cap_node_derive(root, RADISH_RIGHT_SEND);
    if (derived == 0 || derived->rights != RADISH_RIGHT_SEND ||
        derived->parent != root)
        kernel_test_fail(0x80u);
    /* Escalation and unknown bits are refused at the node level. */
    if (cap_node_derive(root, RADISH_RIGHT_QUERY) != 0) kernel_test_fail(0x81u);
    if (cap_node_derive(root, 0x10u) != 0) kernel_test_fail(0x82u);
    /* Equal rights are not delegation: every derived capability must
     * remove at least one source right. */
    if (cap_node_derive(root, root->rights) != 0) kernel_test_fail(0x8du);
    if (cap_node_derive(derived, RADISH_RIGHT_RECV) != 0)
        kernel_test_fail(0x83u);
    /* Revoking the root invalidates the whole subtree. */
    if (cap_node_revoke(root) != 2u) kernel_test_fail(0x84u);
    if (!root->revoked || !derived->revoked) kernel_test_fail(0x85u);
    if (cap_node_rights_check(derived, RADISH_RIGHT_SEND))
        kernel_test_fail(0x86u);
    /* Handle table generation semantics. */
    handle_table_t table;
    handle_table_init(&table);
    cap_node_t *fresh = cap_node_create_root(&endpoint->object, RADISH_RIGHT_SEND);
    if (fresh == 0) kernel_test_fail(0x87u);
    radish_handle_t handle = handle_table_insert(&table, fresh);
    if (handle == RADISH_HANDLE_INVALID) kernel_test_fail(0x88u);
    if (handle_table_lookup(&table, handle) != fresh) kernel_test_fail(0x89u);
    if (!handle_table_close(&table, handle)) kernel_test_fail(0x8au);
    if (handle_table_lookup(&table, handle) != 0) kernel_test_fail(0x8bu);
    if (handle_table_lookup(&table, RADISH_HANDLE_INVALID) != 0)
        kernel_test_fail(0x8cu);
    cap_node_unref(root);
    serial_write("RADISHOS:M5:CAP:PASS\n");
}

void kernel_usermode_test_run(void)
{
    test_unstarted_process_cleanup();
    test_elf_rejections();
    test_user_paging_isolation();
    test_gdt_user_segments();
    test_syscall_return_check();
    test_capability_units();
    /* Full ring-3 program: all syscall gates must pass (exit0). */
    run_elf_test(usermode_test_elf_start, usermode_test_elf_end,
                 "RADISHOS:M5:USERMODE:PASS\n", 0, PROCESS_REASON_EXIT, 0, false);
    serial_write("RADISHOS:M5:SYSCALL:PASS\n");
    serial_write("RADISHOS:M5:UACCESS:PASS\n");
    serial_write("RADISHOS:M5:IPC:PASS\n");
    serial_write("RADISHOS:M5:DERIVE:PASS\n");
    serial_write("RADISHOS:M5:REVOKE:PASS\n");
    /* Fault isolation: kernel-half access, null access, RO write. */
    run_elf_test(fault_kernel_elf_start, fault_kernel_elf_end,
                 "RADISHOS:M5:ISOLATION:PASS\n", 0, PROCESS_REASON_FAULT,
                 0xffffffff80000000ull, true);
    run_elf_test(fault_null_elf_start, fault_null_elf_end,
                 "RADISHOS:M5:FAULT:PASS\n", 0, PROCESS_REASON_FAULT, 0, true);
    run_elf_test(fault_write_elf_start, fault_write_elf_end,
                 "RADISHOS:M5:PROTECTION:PASS\n", 0, PROCESS_REASON_FAULT,
                 RADISH_USER_MMAP_BASE, true);
}

#include <stdint.h>

#include "boot/boot_info.h"
#include "boot/memory_map.h"
#include "debug/format.h"
#include "debug/log.h"
#include "drivers/framebuffer/framebuffer.h"
#include "debug/serial.h"
#include "panic.h"
#include "arch/x86_64/cpu/tss.h"
#include "arch/x86_64/cpu/cpu.h"
#include "arch/x86_64/cpu/gdt.h"
#include "arch/x86_64/cpu/idt.h"
#include "arch/x86_64/cpu/interrupts.h"
#include "arch/x86_64/cpu/exceptions.h"
#include "arch/x86_64/cpu/syscall.h"
#include "arch/x86_64/firmware/acpi.h"
#include "arch/x86_64/interrupt/ioapic.h"
#include "arch/x86_64/interrupt/pic.h"
#include "arch/x86_64/interrupt/timer.h"
#include "arch/x86_64/memory/hhdm.h"
#include "arch/x86_64/memory/paging.h"
#include "mm/pmm.h"
#include "mm/vmm.h"
#include "mm/heap.h"
#include "mm/slab.h"
#include "drivers/pci/pci.h"
#include "drivers/block/virtio_blk.h"
#include "initrd/initrd.h"
#include "proc/scheduler.h"
#if defined(RADISHOS_QEMU_TEST)
extern void kernel_memory_test_run(void);
extern void kernel_scheduler_test_run(void);
extern void kernel_usermode_test_run(void);
extern void kernel_ipc_test_run(void);
extern void kernel_capability_test_run(void);
extern void kernel_initrd_test_run(void);
extern void kernel_dma_test_run(void);
#endif
#if defined(RADISHOS_QEMU_TEST)
#include "../tests/kernel/test.h"
#endif

extern volatile uint64_t limine_base_revision[3];

#if !defined(RADISHOS_QEMU_TEST)
static __attribute__((noreturn)) void halt_forever(void)
{
    /* Idle loop with interrupts enabled so user-space servers
     * (devmgr, supervisor, VFS, shell) can be scheduled and run.
     * hlt with interrupts enabled is woken by timer interrupts. */
    for (;;) {
        __asm__ volatile ("sti; hlt");
    }
}
#endif

void kernel_main(void)
{
    __asm__ volatile ("cli; cld" ::: "memory");
    serial_init();
    log_info("RadishOS M2 kernel entry");

    if (limine_base_revision[2] != 0) {
        log_error("Limine base revision unsupported");
#if defined(RADISHOS_QEMU_TEST)
        kernel_test_fail(0x12);
#else
        kernel_panic("Limine base revision unsupported");
#endif
    }

    kernel_error_t result = boot_info_init();
    if (result != KERNEL_OK) {
        log_error("Boot information validation failed");
        kprint_u64((uint64_t)(-result));
        serial_write("\n");
#if defined(RADISHOS_QEMU_TEST)
        kernel_test_fail(0x12);
#else
        kernel_panic("invalid boot information");
#endif
    }

    if (!x86_cpu_init()) {
#if defined(RADISHOS_QEMU_TEST)
        kernel_test_fail(0x19);
#else
        kernel_panic("required x86-64 CPU features unavailable");
#endif
    }
    const x86_cpu_info_t *cpu = x86_cpu_get_info();
    if (cpu == 0) {
#if defined(RADISHOS_QEMU_TEST)
        kernel_test_fail(0x19);
#else
        kernel_panic("CPU information unavailable");
#endif
    }
    serial_write("[INFO] CPU vendor: ");
    serial_write(cpu->vendor);
    serial_write("\n[INFO] CPU brand: ");
    serial_write(cpu->brand);
    serial_write("\n[INFO] CPU family/model/stepping: ");
    kprint_u64(cpu->family);
    serial_write("/");
    kprint_u64(cpu->model);
    serial_write("/");
    kprint_u64(cpu->stepping);
    serial_write("\n[INFO] CPU address widths: ");
    kprint_u64(cpu->physical_address_bits);
    serial_write(" physical, ");
    kprint_u64(cpu->virtual_address_bits);
    serial_write(" virtual\n");
    serial_write("RADISHOS:M2:CPU:PASS\n");

    if (!x86_hhdm_init() || !pmm_init() || !x86_paging_init() ||
        !vmm_init() || !heap_init()) {
        log_error("M3 memory subsystem initialization failed");
#if defined(RADISHOS_QEMU_TEST)
        kernel_test_fail(0x30u);
#else
        kernel_panic("M3 memory subsystem initialization failed");
#endif
    }
    serial_write("RADISHOS:M3:PMM:READY\n");
    serial_write("RADISHOS:M3:PAGING:READY\n");
    serial_write("RADISHOS:M3:VMM:READY\n");
    serial_write("RADISHOS:M3:HEAP:READY\n");

    /* M6 Foundation: ACPI discovery e parsing MADT. Richiede HHDM e
     * memory map già inizializzati (fatto sopra). L'assenza di tabelle
     * ACPI è uno stato valido (QEMU senza tabelle complete). */
    if (!acpi_init()) {
        log_warn("ACPI: inizializzazione incompleta (tabelle mancanti)");
    } else {
        serial_write("RADISHOS:M6:ACPI:READY\n");
    }

    /* M6 Foundation: I/O APIC. Richiede ACPI già inizializzato. */
    if (acpi_info_get() != 0 && acpi_info_get()->ioapic_count > 0u) {
        if (!ioapic_init()) {
            log_warn("IOAPIC: inizializzazione fallita");
        } else {
            serial_write("RADISHOS:M6:IOAPIC:READY\n");
        }
    } else {
        log_warn("IOAPIC: nessuna istanza ACPI, salto");
    }

    const boot_info_t *info = boot_info_get();
    if (info == 0) {
#if defined(RADISHOS_QEMU_TEST)
        kernel_test_fail(0x12);
#else
        kernel_panic("boot information unavailable");
#endif
    }

    serial_write("[INFO] Bootloader: ");
    serial_write(info->bootloader_name);
    serial_write(" ");
    serial_write(info->bootloader_version);
    serial_write("\n[INFO] Memory regions: ");
    kprint_u64(info->memory_region_count);
    serial_write("\n[INFO] Usable memory bytes: ");
    kprint_u64(info->usable_memory_bytes);
    serial_write("\n[INFO] HHDM offset: ");
    kprint_hex(info->hhdm_offset);
    serial_write("\n[INFO] Paging mode: ");
    kprint_u64(info->paging_mode);
    serial_write("\n");

    framebuffer_info_t framebuffer;
    if (framebuffer_init(&framebuffer)) {
        serial_write("[INFO] Framebuffer: ");
        kprint_u64(framebuffer.width);
        serial_write("x");
        kprint_u64(framebuffer.height);
        serial_write("x");
        kprint_u64(framebuffer.bpp);
        serial_write("\n");
    } else {
        log_info("No usable framebuffer response; serial remains primary");
    }

    if (memory_map_count() == 0 || memory_map_get(0) == 0) {
#if defined(RADISHOS_QEMU_TEST)
        kernel_test_fail(0x12);
#else
        kernel_panic("memory map empty");
#endif
    }

    /* Install kernel-owned CPU tables while IF is still clear. */
    x86_tss_init();
    x86_gdt_init();
    x86_interrupts_init();
    x86_pic_init_masked();
    bool tss_ok=x86_tss_verify();
    bool gdt_ok=x86_gdt_verify();
    bool idt_ok=x86_idt_verify();
    bool pic_ok=x86_pic_is_fully_masked();
    if (!tss_ok) log_error("M2 TSS verification failed");
    if (!gdt_ok) log_error("M2 GDT/TR/selector verification failed");
    if (!idt_ok) log_error("M2 IDT verification failed");
    if (!pic_ok) log_error("M2 legacy PIC mask verification failed");
    if (!tss_ok || !gdt_ok || !idt_ok || !pic_ok) {
#if defined(RADISHOS_QEMU_TEST)
        kernel_test_fail(0x16);
#else
        kernel_panic("GDT/IDT/PIC verification failed");
#endif
    }
    log_info("M2 GDT/TSS/IDT verified; legacy PIC remapped and masked");
    serial_write("RADISHOS:M2:TABLES:PASS\n");
    if (!x86_syscall_init()) {
        log_error("M5 SYSCALL/SYSRETQ initialization failed");
#if defined(RADISHOS_QEMU_TEST)
        kernel_test_fail(0x50u);
#else
        kernel_panic("M5 syscall initialization failed");
#endif
    }
    serial_write("RADISHOS:M5:SYSCALL:READY\n");
    if (!scheduler_init() || !slab_init() || !pci_init()) {
        log_error("M4 scheduler, Slab or PCI initialization failed");
#if defined(RADISHOS_QEMU_TEST)
        kernel_test_fail(0x49u);
#else
        kernel_panic("M4 initialization failed");
#endif
    }
    serial_write("RADISHOS:M4:INIT:PASS\n");
    /* M5f: bootstrap VirtIO Block probe (absence is a valid state). */
    if (!virtio_blk_init()) log_warn("virtio-blk: device absent");

#if defined(RADISHOS_TEST_UNEXPECTED_UD2)
    __asm__ volatile ("ud2");
    kernel_test_fail(0x18);
#elif defined(RADISHOS_TEST_UNEXPECTED_PF)
    *(volatile uint64_t *)(uintptr_t)0x0000400000000000ull = 1u;
    kernel_test_fail(0x1au);
#elif defined(RADISHOS_TEST_FORCE_FAILURE)
    kernel_test_fail_injected();
#elif defined(RADISHOS_QEMU_TEST)
    x86_exception_test_arm();
    __asm__ volatile ("int3");
    if (!x86_exception_test_seen())
        kernel_test_fail(0x13);
    serial_write("RADISHOS:M2:T5:PASS\n");
    x86_exception_ud2_test_arm();
    __asm__ volatile ("ud2");
    if (!x86_exception_ud2_test_seen()) kernel_test_fail(0x17);
    serial_write("RADISHOS:M2:UD2:PASS\n");
    if (!x86_timer_init()) kernel_test_fail(0x14);
    __asm__ volatile ("sti");
    if (!x86_timer_wait_for_ticks(3u)) {
        __asm__ volatile ("cli");
        kernel_test_fail(0x15);
    }
    __asm__ volatile ("cli");
    serial_write("RADISHOS:M2:TIMER:PASS\n");
    kernel_memory_test_run();
    kernel_scheduler_test_run();
    kernel_usermode_test_run();
    kernel_ipc_test_run();
    kernel_capability_test_run();
    kernel_initrd_test_run();
    kernel_dma_test_run();

    /* M6: boot devmgr and Supervisor from the initrd after init. */
    if (initrd_is_ready() && initrd_boot_devmgr_init())
        serial_write("RADISHOS:M6:DEVMGR:PASS\n");
    else
        serial_write("RADISHOS:M6:DEVMGR:FAIL\n");

    if (initrd_is_ready() && initrd_boot_vfs_init())
        serial_write("RADISHOS:M6:VFS:PASS\n");
    else
        serial_write("RADISHOS:M6:VFS:FAIL\n");

    if (initrd_is_ready() && initrd_boot_supervisor_init())
        serial_write("RADISHOS:M6:SUPERVISOR:PASS\n");
    else
        serial_write("RADISHOS:M6:SUPERVISOR:FAIL\n");

    kernel_test_pass();
#else
    if (!x86_timer_init()) kernel_panic("local APIC timer unavailable");
    if (!scheduler_start()) kernel_panic("scheduler start failed");
    __asm__ volatile ("sti");
    serial_write("RADISHOS:M2:ARCH:READY\n");
    serial_write("RADISHOS:M3:MEMORY:READY\n");
    /* M5e: boot the first init process from the validated initrd
     * module; a missing module logs ABSENT and the kernel halts. */
    if (initrd_init() && initrd_boot_first_init())
        serial_write("RADISHOS:M5:INIT:PASS\n");
    else
        serial_write("RADISHOS:M5:INIT:FAIL\n");

    /* M6: boot the devmgr service from the initrd after init. */
    if (initrd_is_ready() && initrd_boot_devmgr_init())
        serial_write("RADISHOS:M6:DEVMGR:PASS\n");
    else
        serial_write("RADISHOS:M6:DEVMGR:FAIL\n");

    /* M6: boot the VFS before the services that depend on it. */
    if (initrd_is_ready() && initrd_boot_vfs_init())
        serial_write("RADISHOS:M6:VFS:PASS\n");
    else
        serial_write("RADISHOS:M6:VFS:FAIL\n");

    /* M6: boot the Supervisor from the initrd after devmgr. */
    if (initrd_is_ready() && initrd_boot_supervisor_init())
        serial_write("RADISHOS:M6:SUPERVISOR:PASS\n");
    else
        serial_write("RADISHOS:M6:SUPERVISOR:FAIL\n");

    halt_forever();
#endif
}

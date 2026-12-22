# M2 — CPU, exceptions and interrupts

**Status: IN PROGRESS.** M2 is not complete until every mandatory gate has passing implementation and CI evidence.

## Scope
- CPUID and guarded MSR access, with a CPU identity/feature report module (`cpu.c`/`cpu.h`).
- Kernel-owned GDT and 64-bit TSS, including IST stacks for critical faults.
- 256-entry IDT and assembly entry stubs with a normalized trap frame.
- Exception dispatcher for vectors 0–31 and fatal diagnostics for unexpected faults.
- Remapped and fully masked legacy PIC with explicit EOI helpers and mask readback.
- Local APIC discovery, x2APIC MSR mode where available, and a single explicit uncacheable xAPIC MMIO HHDM mapping using static bootstrap page-table storage where x2APIC is unavailable.
- PIT channel-2 polling calibration and Local APIC periodic timer.
- GDB/QEMU debug target.
- T5 controlled breakpoint test and controlled UD2 recovery test.
- GDT/TSS/IDT/PIC readback checks.
- BIOS and UEFI QEMU regression, a dedicated `.github/workflows/tests.yml` pipeline, CI artifacts and documentation.

## Acceptance gates
1. GDT reload, segment reload and TSS `ltr` verified by SGDT/STR readback.
2. All 256 IDT entries present and selectors valid; SIDT readback passes.
3. Exception stubs normalize CPU error-code and no-error-code vectors.
4. T5 executes `int3`, validates the saved frame and resumes.
5. Controlled `ud2` reaches vector 6, validates the frame, advances RIP by two bytes and resumes; an unarmed #UD is tested separately and must remain fatal.
6. PIC offsets are 0x20/0x28 and all IRQ lines remain masked by default; mask readback passes.
7. APIC capability and IA32_APIC_BASE checked; xAPIC memory-map overlaps must be reserved and the single UC HHDM MMIO mapping must be installed and verified.
8. PIT channel-2 calibration succeeds and periodic Local APIC timer delivers at least three ticks with EOI.
9. IF enabled only after a valid handler, APIC timer route and EOI path exist.
10. M1 BIOS/UEFI tests, T1/T2 and host tests remain green.
11. Debug launch, CI logs, hashes and artifact evidence retained.

## Explicit non-goals
IOAPIC, SMP, scheduler, context switching, user mode, syscall entry, FPU/SSE ownership, PMM, general-purpose VMM, demand paging and physical hardware certification remain outside M2. Only the single Local APIC MMIO page mapping is permitted.

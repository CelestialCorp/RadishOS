# M2 — CPU, exceptions and interrupts

**Status: IN PROGRESS.** M2 is not complete until every mandatory gate has passing implementation and CI evidence.

## Scope
- CPUID and guarded MSR access, with feature reporting.
- Kernel-owned GDT and 64-bit TSS, including IST stacks for critical faults.
- 256-entry IDT and assembly entry stubs with a normalized trap frame.
- Exception dispatcher for vectors 0–31 and fatal diagnostics for unexpected faults.
- Remapped and fully masked legacy PIC with explicit EOI helpers.
- Local APIC discovery and safe MMIO validation through the Limine HHDM; never assume a physical-to-virtual mapping.
- PIT polling calibration and Local APIC one-shot/periodic timer.
- GDB/QEMU debug target.
- T5 controlled breakpoint exception test and negative exception-path tests.
- BIOS and UEFI QEMU regression, CI artifacts and documentation.

## Acceptance gates
1. GDT reload, segment reload and TSS ltr verified on QEMU.
2. All 256 IDT entries valid; exception stubs normalize CPU error-code and no-error-code vectors.
3. T5 executes int3, reaches vector 3, validates the saved frame and resumes.
4. An injected recoverable ud2 test proves non-breakpoint exception routing.
5. PIC offsets are 0x20/0x28 and all IRQ lines remain masked by default.
6. APIC feature and MSR state checked before MMIO; no APIC access without validated HHDM mapping and aligned address.
7. Timer calibration and tick delivery tested without relying on wall time.
8. IF enabled only after a valid handler and controller route exist.
9. M1 BIOS/UEFI tests, T1/T2 and host tests remain green.
10. Debug launch, CI logs, hashes and artifact evidence retained.

## Explicit non-goals
IOAPIC, SMP, scheduler, context switching, user mode, syscall entry, FPU/SSE ownership, PMM/VMM, page-table editing, demand paging and physical hardware certification remain outside M2.

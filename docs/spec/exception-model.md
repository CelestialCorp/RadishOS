# RadishOS exception and interrupt model — M2

Status: implementation contract for the single-CPU x86-64 bootstrap kernel.

## CPU baseline
M2 retains ADR 0017: x86-64-v1, four-level paging, and no FPU/SIMD use. QEMU TCG uses the ADR 0017 `qemu64` CPU profile. The xAPIC MMIO fallback is therefore exercised when x2APIC is not exposed; the kernel remains compiled for x86-64-v1. Kernel entry executes cli; cld; IF remains clear until kernel-owned GDT, TSS, IDT and controller setup is complete.

## GDT and TSS
The kernel owns its GDT and 64-bit TSS. Selectors: null 0x00, ring-0 code 0x08, ring-0 data 0x10, TSS 0x18. The TSS I/O bitmap offset is beyond the TSS limit. IST1 is reserved for double fault, IST2 for NMI and IST3 for machine check. User descriptors are deferred to M5.

## IDT and frame
The IDT contains 256 present interrupt gates. CPU exceptions use vectors 0–31; legacy PIC vectors are 32–47; Local APIC timer uses vector 64. Unassigned vectors route to a controlled spurious handler. Assembly entry saves general-purpose registers, normalizes vector/error-code layout, clears DF and calls the C dispatcher under the System V x86-64 ABI. FPU/SIMD state is neither used nor saved.

The C frame contains saved general registers followed by vector, error code, RIP, CS, RFLAGS and, when a stack switch occurs, RSP and SS. Handlers must not assume RSP/SS are meaningful for same-privilege entries.

## Exceptions
Unexpected exceptions are fatal and report vector, error code and RIP over serial. Breakpoint (vector 3) is permitted as a controlled diagnostic exception in T5. Invalid opcode (vector 6) is recoverable only when the explicit UD2 test is armed; the handler advances RIP by the two-byte UD2 instruction. Page-fault diagnostics are included; page-table repair and demand paging belong to M3.

## External interrupts and controllers
The legacy 8259 PIC is remapped to vectors 32–47 and left fully masked. The Local APIC is the primary timer controller. If x2APIC is supported it is enabled through guarded MSR access. Otherwise the kernel installs only the APIC MMIO page in the HHDM using static bootstrap page-table storage, marks the mapping uncacheable, validates that any memory-map overlap is reserved, verifies IA32_APIC_BASE and SVR readback, and invalidates the target TLB entry. This is a narrowly scoped device mapping, not a general VMM or physical allocator. A memory-map hole alone is not treated as proof of safety. PIT channel 2 is used only as a bounded polling calibration source. The local APIC periodic timer uses vector 64 and acknowledges each interrupt with the matching xAPIC/x2APIC EOI path. IOAPIC routing and SMP are out of M2.

## Safety invariants
- IF remains clear until the IDT, controller and timer are initialized.
- No vector is enabled without an installed handler.
- No APIC MMIO access is made through an assumed virtual address.
- M2 may install only the single APIC MMIO page mapping; general page-table management remains outside M2.
- Fatal exceptions do not return; only explicitly armed diagnostic exceptions may resume.

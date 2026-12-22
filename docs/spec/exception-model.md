# RadishOS exception and interrupt model — M2

Status: implementation contract for the single-CPU x86-64 bootstrap kernel.

## CPU baseline
M2 retains ADR 0017: x86-64-v1, four-level paging, no FPU/SIMD use, and QEMU qemu64 as the normative emulator CPU. IF remains clear until kernel-owned GDT, TSS, IDT and controller setup is complete.

## GDT and TSS
The kernel owns its GDT and 64-bit TSS. Selectors: null 0x00, ring-0 code 0x08, ring-0 data 0x10, TSS 0x18. The TSS I/O bitmap offset is beyond the TSS limit. IST1 is reserved for double fault, IST2 for NMI and IST3 for machine check. User descriptors are deferred to M5.

## IDT and frame
The IDT contains 256 present interrupt gates. CPU exceptions use vectors 0–31; legacy PIC vectors are 32–47. Unassigned vectors route to a controlled spurious handler. Assembly entry saves general-purpose registers, normalizes vector/error-code layout, clears DF and calls the C dispatcher under the System V x86-64 ABI. FPU/SIMD state is neither used nor saved.

The C frame contains saved general registers followed by vector, error code, RIP, CS, RFLAGS and, when a stack switch occurs, RSP and SS. Handlers must not assume RSP/SS are meaningful for same-privilege entries.

## Exceptions
Unexpected exceptions are fatal and report vector, error code and RIP over serial. Breakpoint (vector 3) is permitted as a controlled diagnostic exception in T5. Page-fault diagnostics are included; page-table repair and demand paging belong to M3.

## External interrupts
The legacy 8259 PIC is remapped to vectors 32–47 and left fully masked until an IRQ handler is registered. EOI is sent only for an acknowledged PIC IRQ. Local APIC physical address, enable state and MMIO mapping must be validated before use. PIT is a calibration source only. IOAPIC routing and SMP are out of M2.

## Safety invariants
- IF remains clear until the IDT, controller and timer are initialized.
- No vector is enabled without an installed handler.
- No APIC MMIO access is made through an assumed virtual address.
- No page-table mutation is performed by M2. If HHDM cannot safely map APIC MMIO, APIC activation is unavailable rather than dereferenced.
- Fatal exceptions do not return; only explicitly armed diagnostic exceptions may resume.

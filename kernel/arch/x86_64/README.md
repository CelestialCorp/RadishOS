# x86-64 Architecture Layer

**Status: M1 and M2 bootstrap architecture implemented and verified in QEMU/OVMF.** This does not certify physical hardware.

This directory owns x86-64-specific mechanisms. Architecture-independent kernel policy should remain outside this tree where practical.

Implemented:
- **M1:** Limine entry contract, higher-half kernel entry and bootstrap CPU assumptions.
- **M2:** CPU feature report, guarded MSR access, GDT, 64-bit TSS/IST, 256-entry IDT, normalized exception/interrupt stubs and dispatcher, legacy PIC masking, Local APIC timer, and QEMU/GDB debug path.
- **M3:** paging/TLB and general virtual/physical memory management remain planned.

M2 keeps the x86-64-v1 code-generation baseline. The QEMU qemu64 profile exercises the xAPIC path; x2APIC remains conditional on CPU support. The M2 APIC mapping is a single uncacheable device-page mapping, not a general VMM.

See [the M2 exception and interrupt contract](../../../docs/spec/exception-model.md), [M2 roadmap and evidence](../../../docs/roadmap/m2-cpu-interrupts.md), and [CPU requirements](../../../docs/spec/cpu-requirements.md).

# x86-64 Architecture Layer

**Status:** planned M0 documentation boundary; implementation begins in later milestones.

This directory is reserved for x86-64-specific mechanisms. Architecture-independent kernel policy should remain outside this tree where practical.

Planned ownership by milestone:
- **M1:** boot entry and the minimum CPU state contract needed for the Limine handoff.
- **M2:** GDT, TSS, IDT, exception handling, interrupt stubs/dispatch, and architectural timer foundations.
- **M3:** paging and TLB mechanisms.
- **M4:** context switching, FPU/SSE state, per-CPU state, and scheduler integration.
- **M5:** syscall entry and user-mode transition.

These are roadmap allocations, not evidence that the files or features already exist. Do not introduce architecture-specific behavior without documenting CPU prerequisites and failure handling.

The minimum supported CPU feature set, paging contract, and QEMU CPU model remain open in [the CPU requirements specification](../../../docs/spec/cpu-requirements.md).

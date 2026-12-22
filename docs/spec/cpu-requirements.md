# x86-64 CPU Requirements — Initial Baseline

**Status:** requirements draft. The exact minimum CPU model and feature bitmap are not yet approved.

## Platform target

The initial kernel target is x86-64. The canary's compiler target triple is `x86_64-unknown-none-elf`; this establishes the compilation target, not a complete hardware compatibility contract.

## Contract da fissare prima di dichiarare il supporto M1

The M1 implementation and its compatibility claim must identify:
- required CPU mode and long-mode assumptions;
- supported paging mode and page sizes;
- required CPUID features, if any;
- NX support policy;
- SSE/FPU state assumptions, the Limine handoff ABI (System V x86-64 without FP/SIMD), and whether the early kernel avoids SIMD;
- supported APIC/timer assumptions for later milestones;
- firmware/bootloader guarantees versus CPU guarantees;
- behavior when an optional feature is unavailable.

## Compatibility policy

Do not infer a minimum processor generation from the target triple. Optional CPU features must be detected before use. Unsupported mandatory features must produce a clear boot-time failure rather than undefined behavior.

## Open questions

- Minimum supported x86-64 architectural baseline.
- Whether NX is mandatory for the first bootable kernel.
- Exact paging mode required from Limine.
- Required FPU/SSE initialization policy.
- QEMU CPU model used for the normative test configuration.

These questions must be resolved with primary architecture documentation and a testable M1 contract. Until then, the current QEMU configuration is a tested environment, not a declared minimum-hardware compatibility baseline.

## Boot-time constraints observed in the Limine contract

The pinned working reference currently recorded by the project is Limine Boot Protocol commit `877c2d4c50e170575f8b8e7fbf7b8fa89b1dc157`; base revision 6 remains a proposal. The protocol specifies the x86-64 handoff ABI as System V without FP/SIMD. For base revision 5 or greater, other CR0/CR4/EFER bits beyond those explicitly specified are cleared; the early kernel must therefore not assume OSFXSR or SIMD state is enabled. The M1 build currently uses `-mgeneral-regs-only` and the ELF verifier rejects FP/SIMD instructions; these are implementation safeguards, not a final CPU compatibility policy.

Source: [Limine Boot Protocol, PROTOCOL.md at immutable commit](https://github.com/Limine-Bootloader/limine-protocol/blob/877c2d4c50e170575f8b8e7fbf7b8fa89b1dc157/PROTOCOL.md) (ABI and x86-64 machine-state sections).

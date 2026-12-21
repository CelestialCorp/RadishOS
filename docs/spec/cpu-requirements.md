# x86-64 CPU Requirements — Initial Baseline

**Status:** requirements draft. The exact minimum CPU model and feature bitmap are not yet approved.

## Platform target

The initial kernel target is x86-64. The canary's compiler target triple is `x86_64-unknown-none-elf`; this establishes the compilation target, not a complete hardware compatibility contract.

## Requirements to fix before M1 boot support

The implementation specification must identify:
- required CPU mode and long-mode assumptions;
- supported paging mode and page sizes;
- required CPUID features, if any;
- NX support policy;
- SSE/FPU state assumptions and whether the early kernel avoids SIMD;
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

These questions must be resolved with primary architecture documentation and a testable M1 contract.

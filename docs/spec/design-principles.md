# Design Principles

**Status:** working principles for M0; these do not settle the kernel architecture style.

1. **Explicit contracts:** component boundaries, inputs, outputs, ownership, and failure behavior must be documented.
2. **Evidence over assumption:** hardware, bootloader, compiler, and emulator guarantees must be tied to a source or a reproducible test.
3. **Small verified steps:** prefer changes that can be built, inspected, and tested independently.
4. **Fail safely:** reject invalid or unsupported states rather than continuing with corrupted assumptions.
5. **Least authority:** grant components only the access required by their documented responsibilities; the enforcement mechanism must be real and tested.
6. **No false isolation claims:** logical ownership, process separation, and hardware DMA isolation are distinct properties.
7. **Portability by need:** the POSIX v0 profile is application-driven and does not promise general conformance.
8. **Decision traceability:** distinguish founder-approved decisions, proposals, deferred questions, and implementation details.
9. **Reproducible development:** pin tool versions and record commands, environment, exit codes, and artifact hashes for normative tests.
10. **Milestone integrity:** future directory structure does not imply implementation or approval ahead of its milestone.

Kernel architecture style, IPC-first scope, and capability model remain subject to their own ADRs.

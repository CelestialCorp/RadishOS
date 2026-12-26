# RadishOS Architecture — Initial Overview

**Status:** high-level project description; unresolved architectural choices remain proposals or open questions.

## Project direction

RadishOS is an experimental x86-64 operating-system project. Its planned development is divided into milestones from boot and CPU initialization through memory management, processes, user space, services, and future system facilities.

This overview describes intended areas of responsibility. It does not declare a microkernel, monolithic kernel, or hybrid architecture decision unless supported by an accepted ADR.

## Major responsibility domains

- **Boot boundary:** bootloader handoff, CPU entry, memory map, and early diagnostics.
- **Kernel core:** privileged execution, CPU state, memory management, scheduling, and controlled interfaces to hardware.
- **Architecture layer:** x86-64-specific CPU, interrupt, paging, and firmware mechanisms.
- **User space:** later applications and system services running outside kernel privilege.
- **Device support:** bootstrap hardware access and, after the driver-placement decision, the general device-driver model.
- **Build and test infrastructure:** reproducible compilation, boot tests, host-side tests, and evidence capture.

## Architectural constraints already approved

- Toolchain family: LLVM/Clang + LLD, with exact versions to be fixed.
- Driver placement: deferred to a dedicated evaluation.
- IOMMU: not a blocker for M0–M4; security requirements are due for M5.
- POSIX: application-driven portability profile v0, not general conformance.
- Test strategy: T1–T5 baseline, with milestone gates and dependencies documented separately.

## Open choices

The detailed initial boot contract and higher-half address layout are accepted in ADRs 0007 and 0008. The kernel architecture style, IPC-first scope, and capability model are explicitly deferred to the user-space/security design before M5 (ADRs 0003–0005); directory names do not decide those topics.

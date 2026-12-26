# M4 — Process and Thread Infrastructure

**Status:** COMPLETE — implementation and acceptance tests passed within the documented M4 scope.  
**Branch:** feature/m1-kernel-canary  
**Pull request:** #1, Draft and unmerged.  
**Base:** main; no direct writes to main.

## Goal

Deliver kernel task/thread bookkeeping, x86-64 context switching, a single-CPU FIFO scheduler, wait/wakeup, synchronization, FPU/SSE state isolation, bootstrap per-CPU data, Slab allocation and PCI configuration-space enumeration.

## In-scope paths

- kernel/arch/x86_64/cpu/context.s
- kernel/arch/x86_64/cpu/fpu.c and fpu.h
- kernel/arch/x86_64/cpu/per_cpu.c and per_cpu.h
- kernel/mm/slab.c and slab.h
- kernel/proc/README.md
- kernel/proc/task.c and task.h
- kernel/proc/thread.c and thread.h
- kernel/proc/scheduler.c and scheduler.h
- kernel/proc/context.c and context.h
- kernel/proc/wait.c and wait.h
- kernel/proc/sync.c and sync.h
- kernel/drivers/pci/pci.c and pci.h
- docs/spec/process-model.md
- docs/spec/dependency-map.md
- docs/spec/performance.md
- docs/roadmap/m4-processes.md
- tests/kernel/test_scheduler.c

Total: 27 paths (21 implementation paths and 6 documentation/test paths).

## Implementation sequence

1. Freeze task/thread, state-transition, context ABI, locking and single-CPU contracts.
2. Implement per-CPU state and FXSAVE/FXRSTOR.
3. Implement and test assembly/C context switching.
4. Implement task and kernel-thread lifecycle.
5. Implement wait queues and IRQ-safe synchronization.
6. Implement FIFO scheduler, idle thread, yield and APIC timer preemption.
7. Implement Slab caches on the M3 heap.
8. Implement PCI configuration mechanism #1 enumeration.
9. Integrate M4 initialization and tests without regressing M1–M3.
10. Run BIOS and UEFI QEMU positive/negative tests and inspect artifacts.
11. Record final commit, workflow runs, artifact hashes, limitations and known warnings.

## Acceptance criteria

- Two or more kernel threads make progress through voluntary yield and timer preemption.
- Exactly one thread is RUNNING on the bootstrap CPU; READY/BLOCKED/TERMINATED membership is consistent.
- Thread stacks and ABI context survive repeated switches.
- FPU/SSE state does not leak between threads.
- Wait/wakeup has no lost wakeups or duplicate ready-queue insertion in tested interleavings.
- Mutex ownership and interrupt-context restrictions are enforced.
- Task creation, thread association, duplicate-start rejection and safe teardown are tested.
- Task references protect concurrent thread creation against task teardown.
- Per-CPU current-thread/tick state and FPU initialization are verified by kernel tests.
- Slab rejects invalid/double frees and returns reusable objects.
- PCI scan enumerates QEMU devices without enabling bus mastering or DMA.
- Existing M1, M2 and M3 tests pass on BIOS and UEFI.
- All required CI workflows succeed on the exact final branch head; artifacts and logs are inspected.
- No known blocking defect remains within this scope.

## Explicit non-goals

Ring 3, user processes, ELF loading, syscalls, IPC, capabilities, shared memory, I/O APIC, AP startup/SMP, DMA/IOMMU, full PCI driver management and AVX/XSAVE are deferred.

## Status tracking

A path's existence or a successful compile is not completion evidence. Record test and CI results against the exact final commit.


## Final verification closeout

**Verified implementation commit:** `c6ef5a9a920802fcc95811b599816fbd618affa7`  
**Final path audit:** 27/27 assigned paths present.  
**CI:** 4/4 workflows succeeded on the exact verified commit.

| Workflow | Run | Event | Result |
| --- | ---: | --- | --- |
| M1 build, host tests, BIOS and UEFI | 51178103093 | push | SUCCESS |
| M1 build, host tests, BIOS and UEFI | 51178113901 | pull_request | SUCCESS |
| M2–M4 CPU, scheduler and interrupt regression | 51178102993 | push | SUCCESS |
| M2–M4 CPU, scheduler and interrupt regression | 51178114137 | pull_request | SUCCESS |

### Inspected artifact digests

| Artifact | ID | SHA-256 |
| --- | ---: | --- |
| M1 push evidence | 17599005446 | `f5967755edbc63a0ddffacd1426ca7f5a7fe04139179caa2dffc419a0bc070e4` |
| M1 PR evidence | 17596454689 | `913529c32974da03003d750cb2f6244b5c713ce6fbfd68c273f914f8e28e1f7c` |
| M2–M4 push evidence | 17597983104 | `0fbadee48451298dcf2a2a4a7dfcc49e05fe77db11d9088a567b5fb6b1c590d8` |
| M2–M4 PR evidence | 17597672061 | `1ce46f08736e764df9cdbaa0e0a4723150e66d4d3a45f93fce09de19e69b94e4` |

### Verified outcomes

- M4 initialization, FPU, per-CPU, scheduler, synchronization, task lifecycle, Slab and PCI markers passed in BIOS and UEFI positive boot logs.
- Injected boot failure, unarmed invalid-opcode exception and fatal page-fault negative tests produced their expected outcomes.
- QEMU GDB remote-stub smoke test passed.
- Compiler-warning scan of final artifacts found no compiler warnings.
- No known blocking defect remains within the documented M4 scope.

### Limitations retained by design

M4 is single-CPU and kernel-thread-only. It does not switch CR3 between tasks, enter Ring 3, load ELF processes, implement syscalls/IPC/capabilities, start secondary CPUs, provide DMA/IOMMU isolation or implement a complete PCI driver framework. Those are deferred to later milestones. QEMU BIOS/UEFI verification is not a claim of physical-hardware certification. Performance objectives are documented; no unmeasured benchmark values are claimed.

PR #1 remains Draft, open and unmerged. The main branch was not modified.

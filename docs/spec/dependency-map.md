# RadishOS M4 Component Dependency Map

## Dependency order

1. M3 foundation: PMM, VMM, HHDM, address spaces and page-granular heap.
2. CPU architecture: CPUID, GDT/TSS/IDT, interrupt stubs and Local APIC timer.
3. Per-CPU bootstrap record and current-thread pointer.
4. FPU/SSE initialization and per-thread FXSAVE state.
5. Assembly/C context-switch contract.
6. Task/thread lifecycle, kernel stack and initial context.
7. IRQ-state guards, wait queues and mutexes.
8. FIFO scheduler, idle thread, yield and timer preemption.
9. Slab caches backed by the M3 heap.
10. PCI configuration-space enumeration.
11. Kernel bootstrap integration and QEMU/BIOS/UEFI regression.

## Directed dependencies

- per_cpu -> thread (current thread), scheduler (CPU-local counters).
- fpu -> cpu feature report and thread FXSAVE areas.
- context.s -> context.c ABI contract.
- task -> address-space reference and thread ownership.
- thread -> heap, FPU, context and task.
- wait -> thread and scheduler state transitions.
- sync -> IRQ flags, thread ownership and wait queues.
- scheduler -> thread, context, per_cpu, timer and sync.
- slab -> heap; Slab is not required to initialize the M3 heap.
- pci -> port I/O only; it is independent of scheduler startup.
- kernel.c -> initialization order and M4 self-tests.

## Initialization constraints

Keep interrupts disabled while setting up CPU-local state and scheduler structures. Initialize Slab only after heap_init succeeds. Do not enable timer preemption until the scheduler has a valid current and idle thread. PCI enumeration is independent. M4 is single-CPU; its interrupt guards are not cross-CPU locks.

## Cyclic dependency prevention

Thread owns thread metadata and stack allocation. Scheduler owns ready-queue membership and dispatch policy. Wait queues request state changes through scheduler APIs. Mutexes use wait queues, but core scheduler queue operations do not depend on mutexes.

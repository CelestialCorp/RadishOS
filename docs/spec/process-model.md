# RadishOS Process and Thread Model

**Status:** M4 implementation contract  
**Target architecture:** x86-64, single bootstrap processor. SMP is deferred.

## Scope

M4 introduces kernel task/thread bookkeeping and kernel-mode scheduling. User processes, Ring 3, ELF loading, syscalls, IPC and capabilities belong to M5.

A task is the kernel ownership container for an address-space reference and a set of kernel threads. A thread is an independently schedulable execution context. All M4 entry points execute in kernel mode.

## Thread states

- NEW: allocated and initialized but not schedulable.
- READY: eligible for scheduler selection.
- RUNNING: executing on the bootstrap CPU.
- BLOCKED: waiting on an explicit wait condition.
- TERMINATED: execution ended; resources can be reclaimed only after no scheduler or wait-queue reference remains.

Allowed transitions: NEW→READY, READY→RUNNING, RUNNING→READY, RUNNING→BLOCKED, BLOCKED→READY, RUNNING→TERMINATED. Invalid transitions fail without changing ownership or queue membership.

## Context and stack

The x86-64 System V context switch preserves callee-saved registers (rbx, rbp, r12–r15), RFLAGS and stack pointer. Caller-saved registers follow the normal C ABI at the call boundary. New threads enter through a C trampoline on a distinct, ABI-aligned kernel stack. Each thread owns an aligned 512-byte FXSAVE image.

## Scheduler

M4 starts with one CPU and a FIFO ready queue. The scheduler has one current thread and one idle thread. Timer-driven preemption and explicit yield use the same dispatch path. The idle thread runs when no ordinary thread is READY.

Scheduler and wait-queue mutations use interrupt-state-preserving critical sections. These guards are single-CPU only and are not SMP locks.

## Wait and synchronization

Wait queues hold blocked threads. Wake removes a thread from exactly one queue and transitions it to READY once. M4 provides an IRQ-safe spinlock for short critical sections and a sleeping mutex for thread context. Mutex acquisition is forbidden in interrupt context. Callers must recheck the waited-on predicate after wakeup.

## Task/address-space relationship

task_create returns one owner reference. task_acquire/task_release protect additional shared references; task_destroy consumes the final owner reference and succeeds only when no threads or additional references remain. Thread creation takes a temporary reference until it has attached the new thread. Task metadata stores a non-owning reference to an M3 address-space object. M4 does not add user mappings or user execution and does not switch CR3 on task/thread changes: all scheduled M4 threads execute in the current kernel address space. The pointer is metadata reserved for the M5 user-process transition; it is not owned or dereferenced by the M4 scheduler. Task teardown must not invalidate an address space still referenced by its threads.

## FPU/SSE

The bootstrap CPU enables baseline FXSAVE/FXRSTOR after CPUID validation. Each thread has an aligned 512-byte FXSAVE image initialized to architectural defaults. Context switches save outgoing and restore incoming state. AVX/XSAVE are deferred.

## Per-CPU

M4 initializes one bootstrap-CPU record with CPU ID, current thread and scheduler tick accounting. AP startup and SMP scheduling are deferred to M9+.

## Slab

The Slab allocator provides size-class caches backed by the M3 heap. It validates object boundaries and rejects duplicate frees. It does not replace the page-granular heap.

## PCI

The initial PCI component enumerates configuration space using mechanism #1 (CF8/CFC), reporting bus/device/function, vendor/device IDs, class/subclass and header type. It does not assign BARs, enable bus mastering, configure DMA or implement a driver framework.

## Failure policy and deferred work

Invalid arguments, exhausted allocations, invalid state transitions and malformed accesses fail closed. User mode, ELF, syscalls, IPC, capabilities, shared memory, DMA/IOMMU, I/O APIC, SMP and extended vector-state management are outside M4.

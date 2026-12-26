# Kernel process and thread subsystem

M4 provides kernel-mode task/thread bookkeeping and a single-CPU scheduler. This directory owns task/thread lifecycle, scheduling policy, context metadata, wait queues and synchronization primitives.

## Ownership boundaries

- task.*: task identity, reference-counted lifetime, address-space reference and owned-thread membership.
- thread.*: thread state, entry point, kernel stack and per-thread architecture state.
- context.*: C-visible context contract and switch orchestration.
- scheduler.*: ready queue, current/idle selection, yield and timer preemption.
- wait.*: blocked-thread queues and wakeup.
- sync.*: IRQ-state-preserving spinlocks and sleeping mutexes.

The scheduler is initially single-CPU. Interrupt guards prevent local timer preemption while mutating scheduler structures; they are not SMP locks. Do not call a sleeping mutex from interrupt context.

User-mode processes, Ring 3, ELF loading, syscalls, IPC and capabilities are M5 work.

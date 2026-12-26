# RadishOS M4 Performance Objectives

These are measurement requirements, not benchmark results. Record QEMU CPU model, compiler/toolchain, optimization flags, timer configuration and iteration count with every measurement.

| Metric | Measurement | Report |
| --- | --- | --- |
| Context-switch cost | cycle counter around switch pair | median, p95, iterations |
| Scheduler selection | cycle counter around ready-queue selection | median, p95, queue depth |
| Yield round trip | two kernel threads yield to one another | cycles per round trip |
| Timer reschedule overhead | tick count and cycle samples | median and p95 |
| Mutex uncontended cost | lock/unlock loop | cycles per pair |
| Mutex contended latency | producer/consumer handoff | median and p95 |
| Slab allocation/free | repeated operations per size class | operations/s and latency |
| PCI enumeration | full scan | elapsed cycles and device count |

## Engineering targets

- FIFO ready-queue insertion, removal and selection are O(1).
- No allocation occurs in the timer-interrupt scheduling path.
- Context switch preserves ABI-required callee-saved registers and each thread's stack.
- Wake never enqueues a thread more than once.
- A Slab cache with free objects does not allocate another backing block.
- Do not use performance numbers as hard pass/fail thresholds until a stable baseline and variance are recorded.

## Evidence

Store raw serial logs and machine-readable output as CI artifacts. Report benchmark values only when measured on the final tested commit. QEMU results characterize the emulated platform, not physical hardware.

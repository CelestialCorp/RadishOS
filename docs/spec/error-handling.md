# Error Handling — Initial Policy

**Status:** M0 policy baseline; concrete error codes and ABI conventions are deferred to the milestones that introduce those interfaces.

## Principles

1. Detect invalid inputs and impossible internal states as close as practical to their source.
2. Do not continue after a failed prerequisite if doing so could corrupt state or conceal the failure.
3. Distinguish recoverable errors, rejected operations, resource exhaustion, and fatal kernel invariants.
4. Preserve enough context for diagnosis without exposing secrets or untrusted memory contents.
5. Validate external data, bootloader responses, device state, and user-provided buffers before use.
6. Never treat a timeout, missing response, or unsupported feature as success.
7. Make failure behavior deterministic where it is part of a test contract.

## Kernel fatal errors

A fatal kernel condition must enter a controlled panic path once that path exists. The panic path should avoid allocating memory, avoid depending on locks that may already be held, emit a bounded diagnostic through available early output, and stop execution in a defined way.

M1 may initially use a minimal halt path; richer exception reporting depends on M2.

## Interface errors

Subsystem APIs must document:
- which inputs can fail validation;
- which resources may be consumed or modified;
- whether partial effects are possible;
- how callers distinguish failure causes;
- whether retry is safe.

The native ABI error convention remains open until M5 ABI design. Do not import POSIX errno semantics into the kernel API by assumption.

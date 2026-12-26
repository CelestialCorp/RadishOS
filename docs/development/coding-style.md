# Coding Style

**Status:** initial conventions for M0/M1; language-specific details may be refined as implementation grows.

## General rules

- Prefer clear, explicit code over clever or compressed constructs.
- Keep functions and modules focused on one responsibility.
- Use descriptive names and document non-obvious invariants.
- Avoid hidden global state and undocumented ownership transfers.
- Check return values and handle errors deliberately.
- Do not silently ignore unsupported hardware or protocol responses.
- Keep architecture-specific code under the relevant architecture directory.
- Keep generated files and build output out of source directories.

## C

- Use standard C declarations and explicit fixed-width integer types where widths matter.
- Use `const` for data that must not be modified through the current interface.
- Make pointer ownership and buffer lengths explicit in interfaces.
- Avoid undefined behavior, unaligned access assumptions, and signed overflow.
- Do not use hosted C library functions in freestanding kernel code unless implemented by RadishOS.
- Keep compiler warnings enabled; warnings promoted to errors in the canary build must be fixed rather than suppressed without explanation.

## Assembly

- Keep assembly limited to architecture-specific entry, state transition, and instruction sequences that cannot be expressed safely in C.
- Document calling convention, register clobbers, stack alignment, and CPU-state assumptions.
- Keep symbol naming and section placement consistent with the linker script.
- The final assembly syntax choice (NASM vs GAS) remains open for its planned M1 ADR; current canary assembly uses GAS syntax.

## Formatting and review

- Use UTF-8 text and LF line endings.
- Follow `.editorconfig` where present.
- Keep diffs focused and avoid unrelated formatting churn.
- Run the checks relevant to changed files and record exact results.
- Do not claim that style conventions are mechanically enforced until a formatter/linter and CI check are configured.

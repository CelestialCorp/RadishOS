# Virtual Address Layout — Initial Proposal

**Status:** Proposed; not an approved architectural decision.

## Purpose

Record the current layout direction so that linker and boot-contract work can proceed without presenting the proposal as settled.

## Proposal

For the first Limine-based kernel, use a non-relocatable ELF image linked directly into the higher half, with the kernel virtual address region beginning at `0xffffffff80000000`. The final load-address relationship, segment layout, and bootloader requirements must be validated against the pinned Limine protocol specification.

The current freestanding canary remains linked at a low address and is not representative of this proposed boot image.

## Constraints

- No segment may be writable and executable at the same time.
- Code, read-only data, and writable data must have explicit segment permissions.
- The layout must not assume a fixed HHDM offset.
- Physical and virtual addresses must not be confused.
- The kernel must validate the bootloader-provided memory map before use.
- Reclaimable bootloader memory must not be reused until all needed responses and structures have been copied or consumed.

## Alternatives

- Relocatable kernel image with a slide.
- Other higher-half base and load-address arrangements supported by the selected protocol revision.

No alternative is rejected as a final architecture decision until the founder approves the layout ADR.

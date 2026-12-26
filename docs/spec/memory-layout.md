# Virtual Address Layout — Initial Proposal

**Status:** Accepted for the initial M1 kernel (ADR 0008).

## Purpose

Record the approved initial kernel layout; future alternatives require a superseding ADR.

## Decision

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

The selected layout is the initial project contract. A relocation slide or different base requires a superseding ADR and updated boot tests.

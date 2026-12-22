# ADR 0016 — Project License

- **Status:** Accepted.
- **Date:** 2026-12-22
- **Authority:** founder decision.
- **Milestone:** M0.

## Context

The repository is public, but public visibility alone does not grant permission to reuse, modify, or redistribute its contents. A license is an M0 root-level deliverable.

## Decision

The founder has explicitly selected **BSD 2-Clause "Simplified" License (SPDX: BSD-2-Clause)** for original RadishOS source code and project documentation.

The exact copyright notice holder has not yet been supplied. The root `LICENSE` file must be created with the correct holder and year before this ADR's implementation is considered complete. Do not invent a legal person or organization from the repository owner name.

## Scope and third-party materials

This decision covers original RadishOS project materials. Third-party components retain their own licenses and notices; this ADR does not relicense upstream components, firmware, generated artifacts, or trademarks. Any exceptions or separately licensed assets must be identified in the relevant inventory.

## Consequences

- Add a root `LICENSE` containing the complete unmodified BSD-2-Clause license text and the approved copyright notice.
- Add an SPDX identifier and copyright attribution to original source files where project policy requires it.
- Keep third-party notices separate and record upstream license obligations.
- Do not claim that third-party components are BSD-2-Clause solely because RadishOS uses BSD-2-Clause.

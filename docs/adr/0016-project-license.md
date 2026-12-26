# ADR 0016 — Project License

- **Status:** Accepted.
- **Date:** 2026-12-22
- **Authority:** founder decision.
- **Milestone:** M0.

## Context

The repository is public, but public visibility alone does not grant permission to reuse, modify, or redistribute its contents. A license is an M0 root-level deliverable.

## Decision

The founder has explicitly selected **BSD 2-Clause "Simplified" License (SPDX: BSD-2-Clause)** for original RadishOS source code and project documentation.

The founder supplied the exact copyright notice holder: `CelestialCorp`. The root `LICENSE` file contains the complete BSD-2-Clause text with `Copyright (c) 2026, CelestialCorp`.

## Scope and third-party materials

This decision covers original RadishOS project materials. Third-party components retain their own licenses and notices; this ADR does not relicense upstream components, firmware, generated artifacts, or trademarks. Any exceptions or separately licensed assets must be identified in the relevant inventory.

## Consequences

- The root `LICENSE` contains the complete unmodified BSD-2-Clause license text and the approved copyright notice.
- New original source files should carry an SPDX identifier and copyright attribution where project policy requires it; existing files are covered by the repository LICENSE unless a file states otherwise.
- Keep third-party notices separate and record upstream license obligations.
- Do not claim that third-party components are BSD-2-Clause solely because RadishOS uses BSD-2-Clause.

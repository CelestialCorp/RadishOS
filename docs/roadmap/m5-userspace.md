# M5 — User Space, IPC, Capabilities and Bootstrap I/O

**Status:** COMPLETE within the approved and documented M5 scope. Post-implementation security/test audit fixes are committed, and the final push + pull-request CI matrix passed on the verified branch head. The founder approved the M5 architecture baseline on 2026-12-23; ADRs 0003–0006, 0009 and 0011 record the accepted scope and were not changed.
**Documentation closeout commit:** `92a510029d0c0f6f7f530c2f7c6974363be28369` (final CI-triggering source commit follows below).
**Branch:** `feature/m1-kernel-canary`
**Pull request:** #1 (Draft, open, unmerged).
**Baseline audited:** `39a88d040915723dc22fb19915ef1c993e382808`.

## Goal

Introduce the first isolated user-space execution environment, a versioned native ABI, process loading, controlled kernel services, IPC and capability enforcement, a bootable initrd with an initial user process, and a deliberately limited DMA/VirtIO block path.

A feature is complete only when its implementation, positive and negative tests, integration, documentation, and CI evidence all exist on the same final branch head. File presence and successful compilation alone are not acceptance evidence.

## Verified starting point

M4 provides a single-CPU kernel scheduler, kernel threads, wait queues, synchronization, FPU/SSE state isolation, Slab, PCI enumeration, and M3 address-space objects. M4 tasks currently treat their address-space pointer as non-owning metadata; scheduled threads still execute in the kernel address space. The GDT currently contains kernel code/data and TSS descriptors only. The page-table mapper currently rejects user-accessible mappings. Limine boot requests currently do not request an initrd module.

The baseline tree contains no M5 implementation paths (Ring 3 entry, uaccess, ELF loader, syscall subsystem, IPC, capability tables, initrd parser, DMA, VirtIO, userland libc, or M5 tests). The M5 roadmap file itself was also absent at the audited baseline.

## Scope and work packages

### M5a — Ring 3 and memory isolation

- Add user code/data GDT descriptors and a validated user-mode entry/return path.
- Define user stack construction and the exact initial register/segment state.
- Add user-page mapping with explicit user/supervisor, writable, and executable policy.
- Add fault-safe user-memory access helpers with canonical-address, range, overflow, and permission validation.
- Ensure kernel mappings remain supervisor-only in every user address space.
- Test CPL3 execution, controlled return, invalid transitions, kernel-memory isolation, user faults, and cleanup.

### M5b — ELF processes and syscall ABI

- Define fixed-width ABI types, error values, syscall numbers, version negotiation, and structure layout.
- Validate ELF64 x86-64 headers and program-header ranges before mapping.
- Load PT_LOAD segments with correct filesz/memsz/BSS and permissions; reject malformed or unsupported images.
- Give each user process an owned address space, process/thread lifecycle, user stack, and deterministic teardown.
- Implement the x86-64 syscall entry and dispatcher with a documented register convention, safe kernel stack transition, argument validation, authorization, and error returns.
- Add the minimum process, memory, logging, IPC, capability, and authorized device syscall surfaces required by later work packages.

### M5c — IPC and base capability objects

- Specify endpoint, message, channel, queueing, blocking, close, and peer-failure semantics.
- Reuse M4 wait queues without lost wakeups or duplicate queue membership.
- Define per-process handle tables, object references, handle validity, and ownership.
- Enforce capability rights at every operation boundary; invalid handles and insufficient rights fail closed.
- Test malformed messages, invalid handles, closed endpoints, backpressure, and lifecycle/refcount edge cases.

### M5d — Capability derivation and revocation

- Define object type and rights representation.
- Permit delegation only with a strict subset of the source rights.
- Track derivation relationships and implement revocation of derived authority.
- Ensure stale/revoked handles cannot be used and object lifetimes remain valid under teardown.
- Test rights escalation attempts, revocation trees, invalid derivation, and concurrent lifecycle edge cases.

### M5e — uSTAR initrd and first init process

- Request and validate the Limine initrd module; never trust an unchecked pointer or size.
- Generate deterministic uSTAR archives and validate headers, checksums, bounds, names, and file sizes while parsing.
- Provide the minimum read-only initrd filesystem interface.
- Load the first init process from the archive and grant only explicitly defined bootstrap capabilities.
- Test absent/corrupt archives, malformed headers, invalid checksums, path/bounds violations, and init startup failure.

### M5f — DMA model and minimal VirtIO block

- Define DMA buffer ownership, direction, alignment, mapping, synchronization, lifetime, and authorization.
- Keep logical capability confinement distinct from hardware DMA isolation.
- Do not claim DMA isolation unless an IOMMU is actually configured and tested.
- Define only the minimum driver-facing contracts needed for the initial VirtIO block path.
- Implement bounded virtqueue handling and block read completion/error paths.
- Test invalid buffers/descriptors, absent device, device errors, and QEMU integration.

### Userland minimum

- Add a freestanding userland build path and a small libc surface for string, memory, basic I/O, allocation, and syscall wrappers.
- Build and execute a minimal C program in Ring 3 through the ELF loader and syscall ABI.
- Keep kernel-private headers and user ABI headers separate.

## Required design decisions before irreversible APIs

The repository's current ADRs explicitly leave these subjects unresolved:

1. ADR 0003: kernel architecture (monolithic, microkernel, or hybrid).
2. ADR 0004: capability object types, rights, delegation, revocation, threat model, and enforcement boundaries.
3. ADR 0005: IPC synchronization, endpoint/channel semantics, message ownership, transfer, backpressure, timeout, cancellation, and peer failure.
4. ADR 0006: driver placement (kernel, user, or justified hybrid) and IRQ/MMIO/DMA mediation.
5. ADR 0011: syscall calling convention, numbering, fixed layouts, error model, version negotiation, and compatibility policy.
6. ADR 0009: uSTAR/initrd contract.
7. `docs/spec/device-ownership.md`: IRQ, MMIO, DMA ownership, IOMMU requirements, and bootstrap device policy.

The founder approved the baseline proposals on 2026-12-23. ADRs 0003–0005 and 0011 are Accepted for the M5 contracts; ADR 0006 is Accepted only for the restricted bootstrap VirtIO Block path while general driver placement remains Deferred; ADR 0009 accepts the uSTAR initrd contract. These decisions do not certify implementation.

## Dependency order

1. Review M4 invariants and produce the M5 threat model and architecture comparison.
2. Propose and accept ADRs 0003–0006 and 0011; define the ABI and security invariants.
3. Implement M5a and prove Ring 3 plus user/kernel memory isolation.
4. Implement M5b and prove ELF loading and safe syscall entry.
5. Implement M5c–M5d and prove capability checks, derivation, and revocation.
6. Implement M5e and boot init from a validated archive.
7. Implement M5f only after driver placement and DMA/IOMMU policy are approved.
8. Add userland libc and an end-to-end user program.
9. Run all M1–M5 regressions on BIOS and UEFI/QEMU, inspect logs and artifacts, and record exact hashes.
10. Audit the final tree, update the roadmap and Notion, and record all limitations and residual risks.

## Acceptance gates

- Every in-scope source/header/build/doc/test path is accounted for in the final tree.
- User-mode execution and return are demonstrated in QEMU; kernel pages are not user-accessible.
- User pointer validation rejects overflow, non-canonical addresses, unmapped ranges, and supervisor-only mappings.
- ELF loader rejects malformed headers, out-of-bounds tables/segments, invalid entry points, and permission violations.
- Syscall entry preserves the documented ABI and rejects unknown calls and invalid arguments.
- IPC and capability operations enforce object ownership and rights; derivation cannot increase authority; revocation invalidates derived handles.
- Initrd parser rejects malformed/corrupt archives and init starts only from validated input.
- DMA ownership and device access are bounded; no unsupported IOMMU isolation claim is made.
- A minimal C user program runs in Ring 3 using the documented ABI.
- All required workflows succeed on the exact final commit; BIOS/UEFI logs, negative tests, and artifacts are inspected.
- No known blocking defect remains within the explicitly approved M5 scope.

## Explicit non-goals

Do not pull M5+ or later work into this milestone: general shared memory, notifications beyond the approved IPC contract, random generator, stack canaries, general W^X hardening, full device manager, VFS/tmpfs, service restart/supervision lifecycle, shell, partitioning/FAT, SMP, networking, GUI, or general POSIX compatibility.

## Audit note

At baseline commit 39a88d040915723dc22fb19915ef1c993e382808, M5 implementation paths were absent. This roadmap and the ADR/specification commits record approved design only; no M5 source implementation, runtime test, or completion is claimed. M1 and M2–M4 regression workflows passed on documentation commit f607bb2d2c52e0a0d9f50a1e7cd04230abdd331e; those runs do not test M5.

## Implementation and audit record (2026-12-24)

M5a–M5f, the userland minimum, ABI/libc surface, initial tests,
documentation and build/CI wiring are implemented. The historical CI
runs below passed on the pre-audit M5 tree. A subsequent source audit
found and corrected capability-rights and ELF page-permission issues;
the updated branch still requires a fresh full CI run before final
acceptance.

### Commits

| Phase | Commit |
|---|---|
| M5a Ring 3 + M5b ELF/syscall | `a89f1e5` |
| M5c IPC/capabilities + M5d derive/revoke | `31f340e` |
| M5e uSTAR initrd + first init | `790eb81` |
| M5f DMA + VirtIO Block bootstrap | `319675b` |
| CI/build integration | `a864ee2` |

### Acceptance gates — evidence

- Ring-3 execution, GDT/TSS/SYSRET, user paging, uaccess rejects —
  `RADISHOS:M5:{SYSCALL:READY,PAGING,GDT,SYSRET,CAP,USERMODE,SYSCALL,UACCESS}:PASS`.
- ELF loader and syscall dispatcher rejects (malformed images, bad
  pointers, unknown syscall numbers) — `tests/kernel/test_usermode.c`
  now exercises bad magic, truncated program-header table, filesz >
  memsz, out-of-bounds segment, byte-disjoint PT_LOAD segments sharing
  one permission page, invalid entry point, no PT_LOAD, and null-guard
  violation. `usermode_test` checks unknown syscall and invalid pointers.
  These are kernel-side rejection tests, not host-side ELF units.
- IPC semantics and capability enforcement (ownership, rights,
  backpressure, derivation without escalation, revocation of derived
  handles) — `RADISHOS:M5:{IPC,DERIVE,REVOKE,ISOLATION,IPC_QUEUE,
  IPC_XPROC,REVOKE_UNIT,CAP_XPROC,REVOKE_XPROC}:PASS`.
- Initrd parser rejects every corrupt class (ADR 0009) and init starts
  only from the validated Limine module —
  `RADISHOS:M5:{INITRD_PARSE,INITRD}:PASS` plus the host integration
  test `make test-initrd` (hand-built round trip, all corruption
  classes, >64 entries, real archive ELF magic).
- Minimal C program in Ring 3 through the documented ABI: `userland/init`
  loads from the initrd, negotiates the ABI, logs, queries the
  bootstrap device capability and exits `RADISH_INIT_EXIT_SUCCESS` —
  `RADISHOS:M5:INIT:PASS`.
- DMA ownership and bounded device access: dedicated kernel pages with
  explicit direction/lifecycle, device capability exposes metadata
  only — `RADISHOS:M5:{DMA,VIRTIO}:PASS`, absent-device case
  `RADISHOS:M5:VIRTIO:ABSENT`; no IOMMU isolation is claimed anywhere
  (ADR 0006, `docs/spec/dma-model.md`).
- Deterministic builds: `tools/mkinitrd.py` archives are byte-identical
  across runs (sha256 `f25a4a88…`); `tools/test-reproducible-build.sh`
  PASS.

### Verification commands (all exit 0 on the final tree)

```
make check-format all verify userland initrd boot-kernel verify-boot \
  verify-negative verify-boot-negative test-libk test-initrd \
  test-toolchain
bash tools/test-reproducible-build.sh
bash /home/user/local-test/qemu-test-local.sh   # ALL PASS, BIOS+UEFI+negatives
```

Historical local QEMU suite was green on three consecutive pre-audit runs; positive log shows
the full ordered marker chain through `RADISHOS:M5:VIRTIO:PASS` and
`RADISHOS:BOOT:PASS` (host exit 33); negatives exit 35 with
`RADISHOS:BOOT:FAIL:INJECTED`.

CI: both workflows green on commit `8e48fb5a` via `workflow_dispatch`
on the session branch — `Build and reproducibility` (run
51655307887) and `RadishOS M2 CPU and interrupt tests` (run
51655311025), every step success, including the M5 userland/initrd
build, `test-initrd`, and the full QEMU marker suite (see
`docs/spec/testing-strategy.md`, "Evidenze M5").

### Post-implementation audit fixes — validated

- Capability rights are now validated by object type and derivation requires a strict (not equal) rights subset.
- Syscall dispatch rejects non-endpoint handles for IPC and revalidates capability rights across preemptible/blocking paths; capability tree and handle-table updates are protected from single-CPU preemption.
- Kernel and Ring 3 tests cover equal-right derivation, equal-right IPC transfer, revoked-handle insertion and device-vs-endpoint rights.
- ELF PT_LOAD segments that share a 4 KiB page are rejected before mapping, preventing one segment from silently inheriting another segment's page permissions.
- The ELF loader also rejects W+X segments, unsupported/dynamic program headers, malformed `p_align`/ABI padding and images exceeding 64 MiB; known metadata headers remain explicitly whitelisted.
- Process anonymous-map rollback and teardown now verify the tracked physical-page ownership before returning frames; failed unstarted init processes are fully cleaned up.
- Handle slots are permanently retired when their 24-bit generation is exhausted, preventing wraparound from making a stale handle valid again.
- DMA descriptors use a fixed stable tombstone pool; freeing returns the physical page but never frees/reuses the descriptor, so double-free checks do not dereference freed metadata.
- VirtIO PCI capability chains/BARs/notify bounds are validated; notification uses the 16-bit queue index; completion count/descriptor ID/length are checked; timeout or unexpected completion pins in-flight DMA buffers and disables further I/O.
- Kernel negative ELF tests cover malformed header/table, segment bounds, page permission overlap, unsupported metadata, image-size limits and entry-point validation.
- Unstarted processes can be safely aborted and fully torn down; init receives its bootstrap QUERY capability before scheduling; BIOS/UEFI tests assert `RADISHOS:M5:ABORT_CLEANUP:PASS`.
- uSTAR generation now rejects traversal/invalid/duplicate/conflicting names, input/output aliasing and archives above 64 MiB; host regression tests are wired into `make test-initrd`.
- QEMU UEFI now checks the full M5 marker suite, including ELF rejection, unstarted-process cleanup and typed capabilities; BIOS checks include the same new markers.
- Missing M5 specs and stale M0–M5 status/index documentation were added or reconciled.

These changes are committed on `feature/m1-kernel-canary` and were validated by the final push and pull-request CI runs recorded in the closeout section below.
### Limitations and residual risks (documented, not blocking)

- **No IOMMU**: hardware DMA isolation is not implemented and not
  claimed; the QEMU device is treated as trusted (ADR 0006).
- **VirtIO legacy unsupported**: the driver implements modern
  virtio-pci (0x1042) only; runners attach
  `virtio-blk-pci,disable-legacy=on`. The legacy function (0x1001) is
  detected and reported as unsupported.
- **Sandbox environment**: the ISO path (`make qemu-test`) requires
  `xorriso` and the pinned Limine release assets, which the offline
  sandbox cannot fetch; local evidence uses the mkdisk BIOS/UEFI suite
  and an explicit `LIMINE_DIR` override (CI keeps the pinned
  URL + SHA256 path). Local Limine is prebuilt 12.0.2 vs pinned 12.12.0.
- **Single CPU, polling driver**: no interrupts, no IRQ routing model
  (deferred with the general driver placement, ADR 0006).


## Final M5 closeout — implementation head `e0a8ce3054df36670c36e9dcb9584180cd31b803`

**M5: COMPLETE within the approved and documented scope.** The final implementation head has passed the full push and pull-request CI matrix. The documentation reconciliation in this commit is followed by a fresh CI-triggering push before the closeout is considered final.

### Required CI matrix — all four workflows SUCCESS on implementation head

- M1 build, host tests, BIOS and UEFI QEMU boot — push run [51673537785](https://github.com/CelestialCorp/RadishOS/actions/runs/51673537785): SUCCESS.
- M1 build, host tests, BIOS and UEFI QEMU boot — pull-request run [51673543955](https://github.com/CelestialCorp/RadishOS/actions/runs/51673543955): SUCCESS.
- M2–M4 CPU, scheduler and interrupt regressions — push run [51673537781](https://github.com/CelestialCorp/RadishOS/actions/runs/51673537781): SUCCESS.
- M2–M4 CPU, scheduler and interrupt regressions — pull-request run [51673543944](https://github.com/CelestialCorp/RadishOS/actions/runs/51673543944): SUCCESS.

Every step in all four jobs completed successfully. The M1 workflow passed pinned LLVM/Clang/LLD 23.1.8 verification, toolchain policy, formatting, T1/ELF verification and negative fixtures, host libk tests, reproducible build, userland/initrd build, initrd tests, BIOS QEMU tests, the complete M5 BIOS marker suite (including VirtIO validation/read1/read2/error), no-device negative case, injected boot failure, fatal exception/page-fault cases, and UEFI/OVMF with the full applicable M5 user-mode/IPC/capability/initrd suite. The M2–M4 regression workflow and QEMU GDB remote-stub smoke test also passed.

### Inspected artifacts for the exact implementation head

- Push artifact [17803464614](https://github.com/CelestialCorp/RadishOS/actions/runs/51673537785/artifacts/17803464614), ZIP SHA-256 `133462f4f6ac42b707fe0e020811da85792d9b7eb95a5bc23ebddacd0086640c`. Its `ci-evidence.txt` records commit `e0a8ce3054df36670c36e9dcb9584180cd31b803`.
- Pull-request artifact [17804500615](https://github.com/CelestialCorp/RadishOS/actions/runs/51673543955/artifacts/17804500615), ZIP SHA-256 `ff36b2b60761422215ca6646b65ae4614a33ac67f58cf020c0312500a63097b3`. Its `ci-evidence.txt` records the GitHub PR test merge commit `a50af99cc8ef12d1a53e5725a86bf9c02191df26`, whose PR head is the same `e0a8ce3` implementation commit.

Both artifacts were downloaded and inspected. BIOS positive logs contain the complete M5 PASS chain: Ring 3/user-mode, syscall/SYSRET, uaccess, ELF rejection, process isolation/fault/protection, IPC queue and cross-process paths, capability types/derivation/revocation and cross-process transfer, initrd parsing and first init, DMA ownership, and VirtIO validation/read1/read2/error/completion. Both BIOS positive logs end with `RADISHOS:BOOT:PASS`. UEFI/OVMF logs contain the full applicable M5 user-mode, IPC, capability, initrd and DMA markers and the expected `RADISHOS:M5:VIRTIO:ABSENT` marker because no disk is attached in that test. BIOS negative logs confirm the expected no-device and injected-boot-failure behavior; fatal exception and page-fault cases reach their expected diagnostics. The apparent `[ERROR]` entries in ELF rejection and user-fault logs are intentional negative tests, followed by their corresponding PASS markers.

The evidence records official LLVM/Clang/LLD 23.1.8. No compiler warnings or errors were found in the artifacts. Non-blocking GitHub Actions runtime deprecation notices are not kernel/compiler failures.

### Scope and residual limitations

- No IOMMU is implemented or claimed; this is a trusted-device bootstrap path, not hardware DMA isolation.
- VirtIO modern PCI only; legacy VirtIO is unsupported.
- The bootstrap block path is polling and single-CPU; no IRQ routing or SMP claim.
- The general driver framework, user-space drivers, hotplug/recovery, ATA/AHCI/NVMe and later driver families remain deferred.
- QEMU/OVMF results are virtual-platform evidence, not physical-hardware certification.

PR #1 remains open, Draft and unmerged. The implementation head above was tested without modifying `main`; `main` remains `1c8646da7f559ab05e3242e40ad41b978b8d1e3d`.

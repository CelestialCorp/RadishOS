# Kernel and User-Space Boundaries

**Status:** conceptual M0 boundary; exact kernel architecture and driver placement remain open/deferred.

## Kernel responsibilities

The kernel necessarily owns privileged CPU state and mechanisms required to enforce isolation and arbitrate shared machine resources. Planned responsibilities include:
- boot handoff and early CPU setup;
- interrupt and exception foundations;
- physical and virtual memory management;
- scheduling and address-space management;
- controlled entry points for future user-space services;
- enforcement of resource permissions and memory protection.

The exact decomposition into subsystems is a future architecture decision, not settled by this list.

## User-space responsibilities

User space is planned for applications and system services that do not require unrestricted kernel privilege. The intended later milestones include init, service supervision, device management, filesystem services, and applications.

The existence of these future directories in the project structure does not mean they are implemented or that every service must run in user space.

## Driver placement

The general driver placement decision is explicitly deferred in ADR 0006. A narrow kernel bootstrap path for early serial diagnostics does not decide the final driver architecture.

## Security boundary

A boundary is meaningful only when backed by enforcement. Separate processes, APIs, or directory names do not prove isolation. Before M5, the project must define privilege transitions, memory access control, IPC authority, resource ownership, and DMA/IOMMU requirements.

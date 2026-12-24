#ifndef RADISHOS_ABI_VERSION_H
#define RADISHOS_ABI_VERSION_H

/* RadishOS ABI version negotiation (ADR 0011).
 *
 * RADISH_ABI_VERSION is the version implemented by this build.
 * Syscall RADISH_SYSCALL_ABI_VERSION negotiates: the caller passes a
 * requested version; the kernel returns the highest version it supports
 * that is <= requested, or RADISH_ERR_VERSION when no compatible
 * version exists (requested < RADISH_ABI_VERSION_MIN_SUPPORTED). */

#define RADISH_ABI_VERSION 1u
#define RADISH_ABI_VERSION_MIN_SUPPORTED 1u

#endif /* RADISHOS_ABI_VERSION_H */

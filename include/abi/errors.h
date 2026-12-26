#ifndef RADISHOS_ABI_ERRORS_H
#define RADISHOS_ABI_ERRORS_H

#include <abi/types.h>

/* RadishOS ABI v1 error codes.
 *
 * Syscalls return >= 0 on success and a negative value -RADISH_ERR_*
 * on failure. These codes are stable ABI values; they are deliberately
 * NOT POSIX errno values (ADR 0011, docs/spec/error-handling.md).
 *
 * Every failure path of a syscall must return one of these codes;
 * kernel panics are never a substitute for an ABI error. */

#define RADISH_OK ((radish_result_t)0)

#define RADISH_ERR_INVALID ((radish_result_t)-1)   /* malformed argument */
#define RADISH_ERR_FAULT ((radish_result_t)-2)     /* invalid user pointer/range */
#define RADISH_ERR_NOMEM ((radish_result_t)-3)     /* allocation failed */
#define RADISH_ERR_DENIED ((radish_result_t)-4)    /* rights check failed */
#define RADISH_ERR_BAD_HANDLE ((radish_result_t)-5)/* unknown/stale/revoked handle */
#define RADISH_ERR_TYPE ((radish_result_t)-6)      /* wrong object type */
#define RADISH_ERR_NOT_FOUND ((radish_result_t)-7) /* object/path does not exist */
#define RADISH_ERR_CLOSED ((radish_result_t)-8)    /* endpoint closed / peer gone */
#define RADISH_ERR_AGAIN ((radish_result_t)-9)     /* non-blocking would block */
#define RADISH_ERR_TOO_BIG ((radish_result_t)-10)  /* exceeds ABI limit */
#define RADISH_ERR_VERSION ((radish_result_t)-11)  /* incompatible ABI version */
#define RADISH_ERR_UNSUPPORTED ((radish_result_t)-12) /* operation not supported */
#define RADISH_ERR_STATE ((radish_result_t)-13)    /* invalid object/process state */
#define RADISH_ERR_EXISTS ((radish_result_t)-14)   /* duplicate/ambiguous entry */
#define RADISH_ERR_IO ((radish_result_t)-15)       /* device I/O failure */
#define RADISH_ERR_RANGE ((radish_result_t)-16)    /* address/size out of range */

#endif /* RADISHOS_ABI_ERRORS_H */

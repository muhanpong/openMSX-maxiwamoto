/* Forced into Tcl's sources for the Switch 2 (libounce, newlib): what its
 * Unix port expects and newlib leaves out. Includes as little as it can:
 * configure's tests declare C library functions themselves. */
#include <sys/types.h>

/* newlib has strlcpy: fake-rfc2553.c must not define its own */
#define HAVE_STRLCPY 1

/* no device files there: copying one fails */
static inline int mknod(const char *path, mode_t mode, dev_t dev)
{
	(void)path; (void)mode; (void)dev;
	return -1;
}

/* newlib's netinet/in.h lacks it */
#ifndef IN6_ARE_ADDR_EQUAL
#define IN6_ARE_ADDR_EQUAL(a, b) (__builtin_memcmp((a), (b), 16) == 0)
#endif

/* Forced into the CMake-built libraries (SDL3, SDL3_ttf) for the Switch 2
 * (libounce, newlib), whose SDL3 is configured as a Unix port. */
#ifndef OPENMSX_LIBOUNCE_SDL_COMPAT_H
#define OPENMSX_LIBOUNCE_SDL_COMPAT_H

/* linked statically, no dynamic API: SDL_dynapi.h turns it off for this
 * (clang's thread-safety annotations, nothing to GCC) and refuses
 * SDL_DYNAMIC_API itself */
#define SDL_THREAD_SAFETY_ANALYSIS 1

#include <dlfcn.h>
#include <errno.h>
#include <pthread.h>
#ifndef RTLD_NOLOAD
#define RTLD_NOLOAD 0
#endif

/* no thread priorities: threads keep the one they start with */
struct sched_param;
static inline int pthread_getschedparam(pthread_t t, int *policy, struct sched_param *p)
{
	(void)t; (void)policy; (void)p;
	return ENOSYS;
}
static inline int pthread_setschedparam(pthread_t t, int policy, const struct sched_param *p)
{
	(void)t; (void)policy; (void)p;
	return ENOSYS;
}
static inline int sched_get_priority_min(int policy) { (void)policy; return 0; }
static inline int sched_get_priority_max(int policy) { (void)policy; return 0; }

/* newlib's struct tm has no UTC offset: times are UTC */
#define tm_gmtoff tm_isdst * 0

#endif

/* kitchen16/time.h - libkitchen16's part of <time.h>: difftime
 * (docs/spec/time.md), which returns a double and so is not in libc16.
 *
 * It needs only time_t, which it declares as libc16's <time.h> does (the
 * same guard), so it can be included before or after <time.h>, or alone.
 * <kitchen16.h> includes it, and with LIBC16_KITCHEN16 defined a libc16
 * that supports it includes it at the end of <time.h>. __cdecl, as libc16's functions are. */

#ifndef _LIBKITCHEN16_TIME_H
#define _LIBKITCHEN16_TIME_H

#include <_libc16.h>

#ifndef _LIBC16_TIME_T
#define _LIBC16_TIME_T
typedef long time_t;
#endif

/* C89 7.12.2.2: t1 - t0 in seconds, exact for every pair. */
double __cdecl difftime(time_t t1, time_t t0);

#endif

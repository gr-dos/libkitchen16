/* kitchen16/stdlib.h - libkitchen16's part of <stdlib.h>: strtod and atof
 * (docs/spec/conv.md), which return a double and so are not in libc16.
 *
 * It needs no type of libc16's and includes nothing but <_libc16.h>: not
 * <stdlib.h>, and above all not <stdio.h>. It can be included before or
 * after <stdlib.h>, or alone; with LIBC16_KITCHEN16 defined, libc16's
 * <stdlib.h> includes it at its end. __cdecl, as libc16's functions are. */

#ifndef _LIBKITCHEN16_STDLIB_H
#define _LIBKITCHEN16_STDLIB_H

#include <_libc16.h>

/* C89 7.10.1.4 and 7.10.1.1: correctly rounded; `inf`, `infinity` and
 * `nan` are accepted, hexadecimal floating constants are not. */
double __cdecl strtod(const char *nptr, char **endptr);
double __cdecl atof(const char *nptr);

#endif

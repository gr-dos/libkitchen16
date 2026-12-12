/* scan.h - the formatted input engine shared by the members of the scanf
 * family (docs/spec/scan.md). Private to the library. */

#ifndef _LIBKITCHEN16_SCAN_H
#define _LIBKITCHEN16_SCAN_H

#include <_libc16.h>
#include <stdarg.h>

/* The next input character, as an unsigned char, or EOF (-1) at the end of
 * the input or on an error. */
typedef int (*__k16_get)(void *ctx);

/* Push back C, the character get returned last. At most one character is
 * pushed back before the next get. */
typedef void (*__k16_unget)(void *ctx, int c);

/* Reads the input as FORMAT directs, storing through the pointers in AP.
 * Returns the number of input items assigned, or EOF if an input failure
 * came before the first conversion. */
int __cdecl __kitchen16_scan(__k16_get get, __k16_unget unget, void *ctx,
                             const char *format, va_list ap);

#endif

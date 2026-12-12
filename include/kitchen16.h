/* kitchen16.h - libkitchen16: the formatted output and input families,
 * string to double conversion and difftime, which libc16 leaves out
 * (docs/spec/fmt.md, fmtio.md, scan.md, conv.md and time.md).
 *
 * One part for each standard header it adds to, without changing it:
 *   <kitchen16/stdio.h>   the printf and scanf families
 *   <kitchen16/stdlib.h>  strtod, atof
 *   <kitchen16/time.h>    difftime
 * This header includes all three, and declares nothing itself; a program
 * may include it, any of the parts, or (with LIBC16_KITCHEN16 defined, in
 * a libc16 that supports it) only the standard headers. Through
 * <kitchen16/stdio.h> it includes libc16's <stddef.h>, <stdarg.h> and
 * <stdio.h>, as it always has. */

#ifndef _LIBKITCHEN16_KITCHEN16_H
#define _LIBKITCHEN16_KITCHEN16_H

#include <kitchen16/stdio.h>
#include <kitchen16/stdlib.h>
#include <kitchen16/time.h>

#endif

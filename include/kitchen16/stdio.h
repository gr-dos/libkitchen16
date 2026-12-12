/* kitchen16/stdio.h - libkitchen16's part of <stdio.h>: the printf and
 * scanf families (docs/spec/fmt.md, fmtio.md and scan.md), which libc16
 * leaves out.
 *
 * It uses libc16's FILE, size_t and va_list, and includes <stdio.h> and
 * <stdarg.h> for them. With LIBC16_KITCHEN16 defined, libc16's <stdio.h>
 * includes this part at its end, after its own types; the #include
 * <stdio.h> below is then a no-op under libc16's guard. Every function is
 * __cdecl, as libc16's are. */

#ifndef _LIBKITCHEN16_STDIO_H
#define _LIBKITCHEN16_STDIO_H

#include <_libc16.h>
#include <stddef.h>
#include <stdarg.h>
#include <stdio.h>

/* C89 7.9.6, C99 7.19.6 for the bounded forms. %e %f %g are correctly
 * rounded at any precision. %p is OOOO (small model) or SSSS:OOOO
 * (compact, large). Not supported: %a, C99 length modifiers and wide
 * characters. */
int __cdecl vsnprintf(char *s, size_t n, const char *format, va_list ap);
int __cdecl snprintf(char *s, size_t n, const char *format, ...);
int __cdecl vsprintf(char *s, const char *format, va_list ap);
int __cdecl sprintf(char *s, const char *format, ...);
int __cdecl vfprintf(FILE *fp, const char *format, va_list ap);
int __cdecl fprintf(FILE *fp, const char *format, ...);
int __cdecl vprintf(const char *format, va_list ap);
int __cdecl printf(const char *format, ...);

/* C89 7.9.6.2, C99 7.19.6 for the v forms. %e %f %g read as strtod does
 * and round once, to a float or (with l or L) a double. %p reads what %p
 * writes. Not supported: %a, C99 length modifiers and wide characters. */
int __cdecl vsscanf(const char *s, const char *format, va_list ap);
int __cdecl sscanf(const char *s, const char *format, ...);
int __cdecl vfscanf(FILE *fp, const char *format, va_list ap);
int __cdecl fscanf(FILE *fp, const char *format, ...);
int __cdecl vscanf(const char *format, va_list ap);
int __cdecl scanf(const char *format, ...);

#endif

/* vfscanf (docs/spec/scan.md): the engine on a stream, through libc16's
 * fgetc and ungetc. */

#include <kitchen16.h>
#include "scan.h"

static int file_get(void *ctx)
{
    return fgetc((FILE *)ctx);
}

static void file_unget(void *ctx, int c)
{
    ungetc(c, (FILE *)ctx);
}

int __cdecl vfscanf(FILE *fp, const char *format, va_list ap)
{
    if (fp == 0)
        return EOF;
    return __kitchen16_scan(file_get, file_unget, fp, format, ap);
}

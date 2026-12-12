/* vsscanf (docs/spec/scan.md): the engine on a string. */

#include <kitchen16.h>
#include "scan.h"

static int str_get(void *ctx)
{
    const unsigned char **p = ctx;
    int c = **p;

    if (c == 0)
        return EOF;
    (*p)++;
    return c;
}

static void str_unget(void *ctx, int c)
{
    const unsigned char **p = ctx;

    (void)c;
    (*p)--;
}

int __cdecl vsscanf(const char *s, const char *format, va_list ap)
{
    const unsigned char *p = (const unsigned char *)s;

    return __kitchen16_scan(str_get, str_unget, &p, format, ap);
}

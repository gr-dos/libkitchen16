/* scanf (docs/spec/scan.md): vfscanf on stdin. */

#include <kitchen16.h>

int __cdecl scanf(const char *format, ...)
{
    va_list ap;

    va_start(ap, format);
    return vfscanf(stdin, format, ap);
}

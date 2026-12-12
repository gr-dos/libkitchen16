/* vscanf (docs/spec/scan.md): vfscanf on stdin. */

#include <kitchen16.h>

int __cdecl vscanf(const char *format, va_list ap)
{
    return vfscanf(stdin, format, ap);
}

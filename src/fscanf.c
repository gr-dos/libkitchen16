/* fscanf (docs/spec/scan.md): vfscanf with the arguments after format. */

#include <kitchen16.h>

int __cdecl fscanf(FILE *fp, const char *format, ...)
{
    va_list ap;

    va_start(ap, format);
    return vfscanf(fp, format, ap);
}

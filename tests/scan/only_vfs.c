/* Calls vfscanf and nothing else of the family (tests/scan/members). */

#include <kitchen16.h>
#include "check.h"

static int f(FILE *fp, const char *format, ...)
{
    va_list ap;
    int r;

    va_start(ap, format);
    r = vfscanf(fp, format, ap);
    va_end(ap);
    return r;
}

int main(void)
{
    int n = 0;

    CHECK(f(stdin, "%d", &n) == EOF);
    return done();
}

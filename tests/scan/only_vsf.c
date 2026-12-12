/* Calls vscanf and nothing else of the family (tests/scan/members). */

#include <kitchen16.h>
#include "check.h"

static int f(const char *format, ...)
{
    va_list ap;
    int r;

    va_start(ap, format);
    r = vscanf(format, ap);
    va_end(ap);
    return r;
}

int main(void)
{
    int n = 0;

    CHECK(f("%d", &n) == EOF);
    return done();
}

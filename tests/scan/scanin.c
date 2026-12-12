/* scanin < SCANIN.TXT: scanf and vscanf read standard input (in text
 * mode, so \r\n is \n), and leave it after the characters they used. */

#include <kitchen16.h>
#include <string.h>
#include "check.h"

static int vsf(const char *format, ...)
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
    int a = 0, b = 0, x = 0;
    char s[16], c = 0;
    double d = 0;
    char line[32];

    CHECK(scanf("%d%d%s", &a, &b, s) == 3);
    CHECK(a == 42 && b == -7 && strcmp(s, "hello") == 0);
    CHECK(vsf("%lf %c%i", &d, &c, &x) == 3);
    CHECK(d == 3.25 && c == 'x' && x == 31);
    /* the \n after 0x1F is still there: %c reads it */
    CHECK(scanf("%c", &c) == 1 && c == '\n');
    CHECK(scanf("%15[^\n]", line) == 1 && strcmp(line, "rest of the lin") == 0);
    CHECK(scanf("%s", line) == 1 && strcmp(line, "e") == 0);
    CHECK(scanf(" %d", &a) == EOF);
    CHECK(vsf("%c", &c) == EOF);
    return done();
}

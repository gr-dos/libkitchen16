/* %n and %p (docs/spec/fmt.md) through sprintf, snprintf, vsprintf and
 * vsnprintf, in the model it is built for: %p is OOOO with near data and
 * SSSS:OOOO with far data, upper case hex, padded as a string; %n stores
 * the count so far (with snprintf, the count that would have been written)
 * in an int, or a long with l, and writes nothing else. */

#include <errno.h>
#include <string.h>
#include <kitchen16.h>
#include "check.h"

#if defined(__COMPACT__) || defined(__LARGE__)
#define FAR 1
#define P1234 "ABCD:1234"
#define PNULL "0000:0000"
#define PMAX  "FFFF:FFFF"
#else
#define FAR 0
#define P1234 "1234"
#define PNULL "0000"
#define PMAX  "FFFF"
#endif

static char buf[40000];

typedef union {
    void *p;
    unsigned w[2];
} P;

static void *mk(unsigned seg, unsigned off)
{
    P u;

    u.w[0] = off;
#if FAR
    u.w[1] = seg;
#else
    (void)seg;
#endif
    return u.p;
}

static int vsp(char *s, const char *f, ...)
{
    va_list ap;
    int r;

    va_start(ap, f);
    r = vsprintf(s, f, ap);
    va_end(ap);
    return r;
}

static int vsnp(char *s, size_t n, const char *f, ...)
{
    va_list ap;
    int r;

    va_start(ap, f);
    r = vsnprintf(s, n, f, ap);
    va_end(ap);
    return r;
}

/* the output and the result of all four functions */
#define ALL(want, f, a) \
    do { \
        CHECK(sprintf(buf, f, a) == (int)strlen(want) && strcmp(buf, want) == 0); \
        CHECK(snprintf(buf, sizeof buf, f, a) == (int)strlen(want) && strcmp(buf, want) == 0); \
        CHECK(vsp(buf, f, a) == (int)strlen(want) && strcmp(buf, want) == 0); \
        CHECK(vsnp(buf, sizeof buf, f, a) == (int)strlen(want) && strcmp(buf, want) == 0); \
    } while (0)

int main(void)
{
    int n, m;
    long l;
    struct { int a; int n; int b; } g;
    char *q;

    /* %p */
    ALL(P1234, "%p", mk(0xABCD, 0x1234));
    ALL(PNULL, "%p", (void *)0);
    ALL(PMAX, "%p", mk(0xFFFF, 0xFFFF));
    ALL(FAR ? "0001:00A0" : "00A0", "%p", mk(1, 0xA0));
    ALL(FAR ? "[ ABCD:1234]" : "[      1234]", "[%10p]", mk(0xABCD, 0x1234));
    ALL(FAR ? "[ABCD:1234 ]" : "[1234      ]", "[%-10p]", mk(0xABCD, 0x1234));
    ALL(FAR ? "[ ABCD:1234]" : "[      1234]", "[%010p]", mk(0xABCD, 0x1234));
    ALL("[" P1234 "]", "[%.2p]", mk(0xABCD, 0x1234));
    ALL("[" P1234 "]", "[%+ #p]", mk(0xABCD, 0x1234));
    ALL("[" P1234 "]", "[%lp]", mk(0xABCD, 0x1234));
    ALL("[" P1234 "]", "[%hp]", mk(0xABCD, 0x1234));
    ALL("[" P1234 "]", "[%1p]", mk(0xABCD, 0x1234));
    CHECK(sprintf(buf, "%*p|%-*p|", 12, mk(0xABCD, 0x1234), -12, mk(0xABCD, 0x1234)) == 26);
    CHECK(strcmp(buf, FAR ? "   ABCD:1234|ABCD:1234   |" : "        1234|1234        |") == 0);
    CHECK(sprintf(buf, "%p %s %p", mk(0xABCD, 0x1234), "x", (void *)0) > 0);
    CHECK(strcmp(buf, P1234 " x " PNULL) == 0);
    /* a real pointer, its own address */
    q = buf;
    CHECK(sprintf(buf + 100, "%p", (void *)q) == (FAR ? 9 : 4));

    /* %n: the count so far, an int */
    n = -1;
    CHECK(sprintf(buf, "abc%n", &n) == 3 && n == 3 && strcmp(buf, "abc") == 0);
    n = -1;
    CHECK(sprintf(buf, "%nabc", &n) == 3 && n == 0);
    n = m = -1;
    CHECK(sprintf(buf, "%5d%n|%-3s%n", 42, &n, "x", &m) == 9 && n == 5 && m == 9);
    CHECK(strcmp(buf, "   42|x  ") == 0);
    n = -1;
    CHECK(snprintf(buf, sizeof buf, "%.3f%n", 1.0, &n) == 5 && n == 5);
    n = -1;
    CHECK(vsp(buf, "ab%ncd", &n) == 4 && n == 2);
    n = -1;
    CHECK(vsnp(buf, sizeof buf, "ab%ncd", &n) == 4 && n == 2);
    /* snprintf: the count that would have been written */
    n = -1;
    CHECK(snprintf(buf, 3, "hello%n!", &n) == 6 && n == 5 && strcmp(buf, "he") == 0);
    n = -1;
    CHECK(snprintf((char *)0, 0, "hello%n", &n) == 5 && n == 5);
    n = -1;
    CHECK(vsnp(buf, 1, "hello%n", &n) == 5 && n == 5 && buf[0] == 0);
    /* flags, width and precision are ignored; * still takes its argument */
    n = m = -1;
    CHECK(sprintf(buf, "ab%-5.3n%+ #010nc", &n, &m) == 3 && n == 2 && m == 2);
    n = -1;
    CHECK(sprintf(buf, "%*n%d", 7, &n, 9) == 1 && n == 0 && strcmp(buf, "9") == 0);
    n = -1;
    CHECK(sprintf(buf, "%.*n%d", 7, &n, 9) == 1 && n == 0);
    /* h is an int; L ignored; l a long; only the target's bytes are written */
    g.a = g.b = 0x5A5A;
    g.n = -1;
    CHECK(sprintf(buf, "abcd%hn", &g.n) == 4 && g.n == 4 && g.a == 0x5A5A && g.b == 0x5A5A);
    g.n = -1;
    CHECK(sprintf(buf, "abcd%Ln", &g.n) == 4 && g.n == 4 && g.a == 0x5A5A && g.b == 0x5A5A);
    l = -1;
    CHECK(sprintf(buf, "abcdef%ln", &l) == 6 && l == 6L);
    l = 0x12345678L;
    CHECK(sprintf(buf, "%ln", &l) == 0 && l == 0L);
    /* nothing is written for %n, and no argument after it is skipped */
    n = -1;
    CHECK(sprintf(buf, "%d%n%d", 1, &n, 2) == 2 && n == 1 && strcmp(buf, "12") == 0);
    /* 32767 characters is the most: a %n there stores 32767; past it the
     * memory functions stop (ERANGE), and a later %n stores nothing */
    n = -1;
    l = -1;
    errno = 0;
    CHECK(snprintf(buf, 10, "%32767d%n%ln", 1, &n, &l) == 32767 && n == 32767 && l == 32767L);
    CHECK(errno == 0);
    n = -1;
    CHECK(sprintf(buf, "%30000d%5000d%n", 1, 2, &n) == -1 && errno == ERANGE && n == -1);
    n = -1;
    errno = 0;
    CHECK(snprintf(buf, 10, "%32767dx%n", 1, &n) == -1 && errno == ERANGE && n == -1);
    return done();
}

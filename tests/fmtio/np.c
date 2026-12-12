/* %n and %p (docs/spec/fmt.md) through fprintf and vfprintf to a file,
 * read back, and printf and vprintf to standard output (np.expect): the
 * same characters as sprintf gives, in the model the program is built
 * for, and %n's count of characters written so far by this call. */

#include <string.h>
#include <kitchen16.h>
#include "check.h"

#if defined(__COMPACT__) || defined(__LARGE__)
#define P1234 "ABCD:1234"
#define SEG(u, s) ((u).w[1] = (s))
#else
#define P1234 "1234"
#define SEG(u, s) ((void)(s))
#endif

#define TMP "NP.TMP"

typedef union {
    void *p;
    unsigned w[2];
} P;

static int vfp(FILE *fp, const char *f, ...)
{
    va_list ap;
    int r;

    va_start(ap, f);
    r = vfprintf(fp, f, ap);
    va_end(ap);
    return r;
}

static int vp(const char *f, ...)
{
    va_list ap;
    int r;

    va_start(ap, f);
    r = vprintf(f, ap);
    va_end(ap);
    return r;
}

int main(void)
{
    P u;
    FILE *fp;
    char back[64];
    int n = -1, m = -1, k;
    long l = -1, l2 = -1;
    const char *want = "[" P1234 "]x[" P1234 "    ]yy";

    u.w[0] = 0x1234;
    SEG(u, 0xABCD);

    fp = fopen(TMP, "wb");
    CHECK(fp != 0);
    if (fp == 0)
        return done();
    CHECK(fprintf(fp, "[%p]%nx", u.p, &n) == (int)strlen(P1234) + 3);
    CHECK(n == (int)strlen(P1234) + 2);
    CHECK(vfp(fp, "[%-*p]%lnyy", (int)strlen(P1234) + 4, u.p, &l) == (int)strlen(P1234) + 8);
    CHECK(l == (long)strlen(P1234) + 6);
    CHECK(fclose(fp) == 0);
    fp = fopen(TMP, "rb");
    CHECK(fp != 0);
    if (fp == 0)
        return done();
    k = (int)fread(back, 1, sizeof back, fp);
    fclose(fp);
    remove(TMP);
    CHECK(k == (int)strlen(want) && memcmp(back, want, k) == 0);

    /* past 32767 characters a stream function carries on writing, so a
     * later %n is reached: an int stores 32767, a long the exact count; the
     * call fails with ERANGE */
    fp = fopen("NUL", "wb");
    CHECK(fp != 0);
    if (fp) {
        n = -1;
        l = -1;
        CHECK(fprintf(fp, "%30000d%5000d%n%ln", 1, 2, &n, &l) == -1 && n == 32767 && l == 35000L);
        l = -1;
        CHECK(vfp(fp, "%32767d%ln", 1, &l) == 32767 && l == 32767L);
        l = -1;
        CHECK(vfp(fp, "%32767dx%ln%32767d%ln", 1, &l, 2, &l2) == -1 && l == 32768L && l2 == 65535L);
        fclose(fp);
    }

    /* standard output: np.expect has the lines */
    CHECK(printf("[%p]%n\n", u.p, &n) == (int)strlen(P1234) + 3);
    CHECK(n == (int)strlen(P1234) + 2);
    CHECK(vp("%n<%6p>%n\n", &m, u.p, &n) == (strlen(P1234) > 6 ? (int)strlen(P1234) : 6) + 3);
    CHECK(m == 0 && n == (strlen(P1234) > 6 ? (int)strlen(P1234) : 6) + 2);
    return done();
}

/* stk_scan [-v]: the stack sscanf and fscanf use (docs/spec/scan.md,
 * "Memory and stack"), on inputs that reach every path: each conversion,
 * scansets, overflowing integers, and floating numbers of every kind
 * (800-digit and longer, halfway, subnormal, overflowing, inf and nan) to a
 * float and to a double. fscanf reads a file through libc16's fgetc, read
 * and DOS, so its figure includes theirs (and possibly a few tens of bytes
 * of interrupt, see lib/stack.h). */

#include "lib/stack.h"

#define LIMIT_SS 320u
#define LIMIT_FS 480u
#define TMP "STKSCAN.TMP"

static char longbuf[1400];

static const char *const fmts[] = {
    "%lf%n", "%f", "%d %s %c %[a-z]", "%li%lx%lo%lu", "%5c%[^,],%*d%%", "%le %Lg %e %g"
};
#define NF (sizeof fmts / sizeof fmts[0])

static const char *strs[] = {
    "0", "1.5", "-1.7976931348623159e308", "1e-400", "4.9406564584124654e-324",
    "2.4703282292062328e-324 1e39 1.4e-45 7e-46", "inf nan(abc) -infinity nan",
    "1.00000000000000011102230246251565404236316680908203125",
    "99999999999999999999 -0x7fffffff 01777 4294967296", "  abc xy, 12 %", "1e", "", "x", 0
};

static struct high ss[] = { { "sscanf", 0, 0 } };
static struct high fs[] = { { "fscanf", 0, 0 } };

static void fill(char *p, unsigned n, char c)
{
    while (n--)
        *p++ = c;
}

static void both(const char *s, unsigned at)
{
    FILE *f;
    unsigned i;

    for (i = 0; i < NF; i++) {
        note(ss, measure(K_SSCANF, (fn_t)sscanf, 0.0, 0.0, 0, (void *)s, fmts[i]), at * NF + i);
        f = fopen(TMP, "wb");
        CHECK(f != 0);
        if (f == 0)
            return;
        fputs(s, f);
        fclose(f);
        f = fopen(TMP, "rb");
        CHECK(f != 0);
        if (f == 0)
            return;
        note(fs, measure(K_FSCANF, (fn_t)fscanf, 0.0, 0.0, 0, f, fmts[i]), at * NF + i);
        fclose(f);
    }
}

int main(int argc, char **argv)
{
    unsigned i;
    int v = has_v(argc, argv);

    for (i = 0; strs[i]; i++)
        both(strs[i], i);
    strcpy(longbuf, "1.00000000000000011102230246251565404236316680908203125");
    fill(longbuf + strlen(longbuf), 1300, '0');
    strcpy(longbuf + strlen(longbuf), "1");
    both(longbuf, 100);
    fill(longbuf, 1390, '9');
    longbuf[1390] = 0;
    both(longbuf, 101);
    remove(TMP);
    report(ss, 1, LIMIT_SS, v);
    report(fs, 1, LIMIT_FS, v);
    return done();
}

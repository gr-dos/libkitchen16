/* Field widths are taken as at most 32767, however they are written: on an
 * input of 33,000 characters, each suppressed conversion below reads
 * exactly 32767 of them (%n), through sscanf and through fscanf, and the
 * stream continues after them. A width that wrapped in 16 bits (65536 to
 * 0, "no width"; 65537 to 1) would read all of them, or one. Nothing is
 * stored but the counts, so the destinations are bounded. */

#include <kitchen16.h>
#include "check.h"

#define LEN 33000u
#define TMP "WIDTHS.TMP"

static char big[LEN + 1];

static const char *const fmts[] = {
    "%*32767c%n", "%*32768c%n", "%*65535c%n", "%*65536c%n", "%*65537c%n", "%*100000c%n",
    "%*131073c%n", "%*99999999999999999999c%n", "%*65536s%n", "%*65537s%n",
    "%*65536[z]%n", "%*65537[^!]%n", "%*00065536c%n"
};
#define NF (sizeof fmts / sizeof fmts[0])

int main(void)
{
    FILE *fp;
    unsigned i, rest;
    int n, r;

    for (i = 0; i < LEN; i++)
        big[i] = 'z';
    big[LEN] = 0;

    for (i = 0; i < NF; i++) {
        n = -1;
        r = sscanf(big, fmts[i], &n);
        check(r == 0 && n == 32767, i);
    }
    n = -1;
    CHECK(sscanf(big, "%*32766c%n", &n) == 0 && n == 32766);

    fp = fopen(TMP, "wb");
    CHECK(fp != 0 && fwrite(big, 1, LEN, fp) == LEN && fclose(fp) == 0);
    for (i = 0; i < NF; i++) {
        fp = fopen(TMP, "rb");
        CHECK(fp != 0);
        if (fp == 0)
            break;
        n = -1;
        r = fscanf(fp, fmts[i], &n);
        rest = 0;
        while (fgetc(fp) == 'z')
            rest++;
        check(r == 0 && n == 32767 && rest == LEN - 32767u, 100 + i);
        fclose(fp);
    }
    remove(TMP);
    return done();
}

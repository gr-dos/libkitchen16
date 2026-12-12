/* %p in the scanf family (docs/spec/scan.md) reads what printf's %p writes,
 * in the model it is built for: 1 to 4 hex digits, any case, and with far
 * data a colon and 1 to 4 more (segment:offset). */

#include <string.h>
#include <kitchen16.h>
#include "check.h"

#if defined(__COMPACT__) || defined(__LARGE__)
#define FAR 1
#else
#define FAR 0
#endif

typedef union {
    void *p;
    unsigned w[2];
} P;

static int is(void *p, unsigned seg, unsigned off)
{
    P u;

    u.p = p;
#if FAR
    return u.w[0] == off && u.w[1] == seg;
#else
    (void)seg;
    return u.w[0] == off;
#endif
}

int main(void)
{
    P u;
    void *p, *q;
    char buf[32], c;
    int n, x;
    FILE *fp;

    /* what %p writes reads back */
    p = (void *)&x;
    CHECK(sprintf(buf, "%p", p) > 0);
    q = 0;
    CHECK(sscanf(buf, "%p", &q) == 1 && q == p);
    u.w[0] = 0x1234;
    u.w[1] = 0xABCD;
    CHECK(sprintf(buf, " %p|", u.p) > 0);
    q = 0;
    CHECK(sscanf(buf, "%p|%n", &q, &n) == 1 && is(q, 0xABCD, 0x1234) && n == (FAR ? 11 : 6));

#if FAR
    CHECK(sscanf("abcd:12ef", "%p", &q) == 1 && is(q, 0xABCD, 0x12EF));
    CHECK(sscanf("1:2", "%p", &q) == 1 && is(q, 1, 2));
    CHECK(sscanf("0000:0000", "%p", &q) == 1 && q == 0);
    /* at most 4 digits a part: "12345" has no colon after 4 */
    n = -1;
    CHECK(sscanf("12345:1", "%p%n", &q, &n) == 0 && n == -1);
    CHECK(sscanf("1234:56789", "%p%c", &q, &c) == 2 && is(q, 0x1234, 0x5678) && c == '9');
    CHECK(sscanf("ABCD", "%p", &q) == 0);
    CHECK(sscanf("ABCD:", "%p", &q) == 0);
    CHECK(sscanf("ABCD:x", "%p", &q) == 0);
    CHECK(sscanf(":1234", "%p", &q) == 0);
    CHECK(sscanf("ABCD:1234", "%6p%c", &q, &c) == 2 && is(q, 0xABCD, 0x1) && c == '2');
    CHECK(sscanf("ABCD:1234", "%5p", &q) == 0);
#else
    CHECK(sscanf("abcd", "%p", &q) == 1 && is(q, 0, 0xABCD));
    CHECK(sscanf("7", "%p", &q) == 1 && is(q, 0, 7));
    CHECK(sscanf("0000", "%p", &q) == 1 && q == 0);
    CHECK(sscanf("12345", "%p%c", &q, &c) == 2 && is(q, 0, 0x1234) && c == '5');
    CHECK(sscanf("12:34", "%p%c", &q, &c) == 2 && is(q, 0, 0x12) && c == ':');
    CHECK(sscanf("1234", "%3p%c", &q, &c) == 2 && is(q, 0, 0x123) && c == '4');
#endif
#if FAR
    CHECK(sscanf("0x12", "%p", &q) == 0);
#else
    CHECK(sscanf("0x12", "%p%c", &q, &c) == 2 && q == 0 && c == 'x');
#endif
    CHECK(sscanf("x12", "%p", &q) == 0);
    CHECK(sscanf("-12", "%p", &q) == 0);
    CHECK(sscanf("", "%p", &q) == EOF);
    CHECK(sscanf("   ", "%p", &q) == EOF);
    /* suppressed: no argument, not counted */
    n = -1;
    CHECK(sscanf(FAR ? "1:2 3" : "12 3", "%*p%d", &n) == 1 && n == 3);
    /* the same through a stream, which continues after the item */
    fp = fopen("PTR.TMP", "wb");
    CHECK(fp != 0 && fputs(FAR ? "ABCD:1234z" : "1234z", fp) >= 0 && fclose(fp) == 0);
    fp = fopen("PTR.TMP", "rb");
    CHECK(fp != 0);
    if (fp) {
        q = 0;
        CHECK(fscanf(fp, "%p", &q) == 1 && is(q, 0xABCD, 0x1234));
        CHECK(fgetc(fp) == 'z');
        fclose(fp);
    }
    /* a pointer of full length at the very end of a file: the item ends at
     * its 4th digit, so nothing is read after it and the end of the file is
     * not met until the next read */
    fp = fopen("PTR.TMP", "wb");
    CHECK(fp != 0 && fputs(FAR ? "ABCD:1234" : "1234", fp) >= 0 && fclose(fp) == 0);
    fp = fopen("PTR.TMP", "rb");
    CHECK(fp != 0);
    if (fp) {
        q = 0;
        n = -1;
        CHECK(fscanf(fp, "%p%n", &q, &n) == 1 && is(q, 0xABCD, 0x1234) && n == (FAR ? 9 : 4));
        CHECK(!feof(fp) && !ferror(fp));
        CHECK(fgetc(fp) == EOF && feof(fp));
        fclose(fp);
    }
    /* shorter parts need the character after them, and with far data a
     * first part of 4 digits still reads its colon */
    fp = fopen("PTR.TMP", "wb");
    CHECK(fp != 0 && fputs(FAR ? "ABCD:12" : "12", fp) >= 0 && fclose(fp) == 0);
    fp = fopen("PTR.TMP", "rb");
    CHECK(fp != 0);
    if (fp) {
        CHECK(fscanf(fp, "%p", &q) == 1 && is(q, 0xABCD, 0x12) && feof(fp));
        fclose(fp);
    }
#if FAR
    fp = fopen("PTR.TMP", "wb");
    CHECK(fp != 0 && fputs("ABCD", fp) >= 0 && fclose(fp) == 0);
    fp = fopen("PTR.TMP", "rb");
    CHECK(fp != 0);
    if (fp) {
        CHECK(fscanf(fp, "%p", &q) == 0 && feof(fp));
        fclose(fp);
    }
#endif
    remove("PTR.TMP");
    return done();
}

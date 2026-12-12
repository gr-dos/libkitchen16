/* What the stream functions do without a readable stream: a null stream
 * returns EOF and leaves errno alone; a stream open only for writing, and
 * one at its end, are an input failure (EOF) before any conversion; after
 * a conversion, the count. An input that is not there is never read: a
 * matching failure leaves the character for the next read. */

#include <errno.h>
#include <kitchen16.h>
#include "check.h"

#define TMP "SCANERR.TMP"

int main(void)
{
    FILE *fp;
    int a = 0, b = 0;

    errno = 1234;
    CHECK(fscanf((FILE *)0, "%d", &a) == EOF);
    CHECK(errno == 1234);

    fp = fopen(TMP, "w");
    CHECK(fp != 0);
    CHECK(fscanf(fp, "%d", &a) == EOF);
    CHECK(fputs("12 x", fp) >= 0);
    CHECK(fclose(fp) == 0);

    fp = fopen(TMP, "r");
    CHECK(fp != 0);
    CHECK(fscanf(fp, "%d%d", &a, &b) == 1 && a == 12);
    CHECK(fgetc(fp) == 'x');
    CHECK(fscanf(fp, "%d", &a) == EOF);
    CHECK(fscanf(fp, "") == 0);
    CHECK(fscanf(fp, " ") == 0);
    CHECK(fscanf(fp, "%n", &a) == 0 && a == 0);
    CHECK(fclose(fp) == 0);
    CHECK(remove(TMP) == 0);

    /* sscanf's string is not written, and an empty format reads nothing */
    CHECK(sscanf("", "") == 0);
    CHECK(sscanf("abc", "") == 0);
    CHECK(sscanf("", "%d", &a) == EOF);
    return done();
}

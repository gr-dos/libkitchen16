/* fscan FILE: every line of a data file of tests/scan (README.txt) through
 * fscanf (pass 0) and vfscanf (pass 1) on a binary file holding the input:
 * the return value, errno, the bytes written to each target, and that the
 * stream then continues with the input after the characters used (so at
 * most the one character that ended an item was pushed back). */

#include <errno.h>
#include <kitchen16.h>
#include "lib/sdata.h"

#define TMP "SCAN.TMP"

static int vfs(FILE *fp, const char *format, ...)
{
    va_list ap;
    int r;

    va_start(ap, format);
    r = vfscanf(fp, format, ap);
    va_end(ap);
    return r;
}

#define T tb[0], tb[1], tb[2], tb[3], tb[4], tb[5], tb[6], tb[7]

/* The rest of the stream is the input after l->used characters? */
static int rest(FILE *fp, const struct sline *l)
{
    unsigned i = l->used;
    int c;

    while ((c = fgetc(fp)) != EOF) {
        if (i >= l->inlen || (unsigned char)l->input[i] != c)
            return 0;
        i++;
    }
    return i == l->inlen;
}

int main(int argc, char **argv)
{
    struct sline l;
    FILE *fp;
    int r, pass, e;

    if (argc != 2 || data_open(argv[1]))
        return 2;
    while (data_next(&l)) {
        fp = fopen(TMP, "wb");
        if (fp == 0 || fwrite(l.input, 1, l.inlen, fp) != l.inlen || fclose(fp) != 0) {
            data_fail_msg(&l, "fopen", "cannot write " TMP);
            continue;
        }
        for (pass = 0; pass < 2; pass++) {
            fp = fopen(TMP, "rb");
            if (fp == 0) {
                data_fail_msg(&l, "fopen", "cannot read " TMP);
                break;
            }
            data_fill(pass);
            errno = 0;
            r = pass ? vfs(fp, l.format, T) : fscanf(fp, l.format, T);
            e = errno;
            if (!data_pass(&l, pass, pass ? "vfscanf" : "fscanf", r, e)) {
                fclose(fp);
                break;
            }
            if (!rest(fp, &l)) {
                data_fail_msg(&l, pass ? "vfscanf" : "fscanf", "the stream does not continue after the characters used");
                fclose(fp);
                break;
            }
            fclose(fp);
        }
    }
    remove(TMP);
    return data_done();
}

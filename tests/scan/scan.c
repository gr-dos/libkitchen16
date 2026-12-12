/* scan FILE: every line of a data file of tests/scan (README.txt) through
 * sscanf (pass 0) and vsscanf (pass 1), with eight target pointers: the
 * return value, errno and the bytes written to each target. */

#include <errno.h>
#include <kitchen16.h>
#include "lib/sdata.h"

static int vss(const char *s, const char *format, ...)
{
    va_list ap;
    int r;

    va_start(ap, format);
    r = vsscanf(s, format, ap);
    va_end(ap);
    return r;
}

#define T tb[0], tb[1], tb[2], tb[3], tb[4], tb[5], tb[6], tb[7]

int main(int argc, char **argv)
{
    struct sline l;
    int r;

    if (argc != 2 || data_open(argv[1]))
        return 2;
    while (data_next(&l)) {
        data_fill(0);
        errno = 0;
        r = sscanf(l.input, l.format, T);
        if (!data_pass(&l, 0, "sscanf", r, errno))
            continue;
        data_fill(1);
        errno = 0;
        r = vss(l.input, l.format, T);
        data_pass(&l, 1, "vsscanf", r, errno);
    }
    return data_done();
}

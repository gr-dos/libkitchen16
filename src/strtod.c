/* strtod: decimal text to the nearest double, exactly (docs/spec/conv.md).
 *
 * This member recognises the syntax and handles inf and nan; the digits
 * go to the exact conversion that the scanf family shares (k_dec.c,
 * kdec.h), which rounds them once. Not reentrant (k_dec's static big
 * integers). Stack: about 100 bytes with k_dec below it. */

#include <kitchen16.h>
#include "kdec.h"

typedef unsigned short u16;

static union {
    double d;
    u16 w[4];
} res;

static double setbits(unsigned w3, unsigned w2, unsigned w1, unsigned w0)
{
    res.w[3] = w3;
    res.w[2] = w2;
    res.w[1] = w1;
    res.w[0] = w0;
    return res.d;
}

#define SIGN(neg) ((neg) ? 0x8000u : 0u)

#define lower(c) ((c) | 32)

static int isword(int c)
{
    return (c >= '0' && c <= '9') || c == '_' || (lower(c) >= 'a' && lower(c) <= 'z');
}

double __cdecl strtod(const char *nptr, char **endptr)
{
    const char *p = nptr, *q, *e;
    int neg = 0, c, seenpt = 0, anydig = 0, sg;
    long ex;

    while ((unsigned char)*p == ' ' || ((unsigned char)*p >= 9 && (unsigned char)*p <= 13))
        p++;
    if (*p == '+' || *p == '-') {
        neg = *p == '-';
        p++;
    }
    c = (unsigned char)*p;
    e = 0;

    if (lower(c) == 'i') {
        if (lower((unsigned char)p[1]) == 'n' && lower((unsigned char)p[2]) == 'f') {
            e = p + 3;
            if (lower((unsigned char)p[3]) == 'i' && lower((unsigned char)p[4]) == 'n'
                && lower((unsigned char)p[5]) == 'i' && lower((unsigned char)p[6]) == 't'
                && lower((unsigned char)p[7]) == 'y')
                e = p + 8;
            if (endptr)
                *endptr = (char *)e;
            return setbits(0x7FF0 | SIGN(neg), 0, 0, 0);
        }
    } else if (lower(c) == 'n') {
        if (lower((unsigned char)p[1]) == 'a' && lower((unsigned char)p[2]) == 'n') {
            e = p + 3;
            if (p[3] == '(') {
                q = p + 4;
                while (isword((unsigned char)*q))
                    q++;
                if (*q == ')')
                    e = q + 1;
            }
            if (endptr)
                *endptr = (char *)e;
            return setbits(0x7FF8 | SIGN(neg), 0, 0, 0);
        }
    }

    /* digits, one point */
    __kitchen16_dec_start();
    ex = 0;
    q = p;
    for (;;) {
        c = (unsigned char)*q;
        if (c >= '0' && c <= '9') {
            anydig = 1;
            __kitchen16_dec_digit(c - '0', seenpt);
        } else if (c == '.' && !seenpt) {
            seenpt = 1;
        } else
            break;
        q++;
    }
    if (!anydig) {
        if (endptr)
            *endptr = (char *)nptr;
        return setbits(0, 0, 0, 0);
    }
    e = q;
    if (lower(c) == 'e') {
        const char *s = q + 1;
        long v;

        sg = 0;
        if (*s == '+' || *s == '-') {
            sg = *s == '-';
            s++;
        }
        if (*s >= '0' && *s <= '9') {
            v = 0;
            while (*s >= '0' && *s <= '9') {
                if (v < 100000000L)
                    v = (v << 3) + (v << 1) + (*s - '0');
                s++;
            }
            ex = sg ? -v : v;
            e = s;
        }
    }
    if (endptr)
        *endptr = (char *)e;
    __kitchen16_dec_end(neg, ex, 0, res.w);
    return res.d;
}

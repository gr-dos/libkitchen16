/* scan: the formatted input engine of the scanf family (docs/spec/scan.md).
 *
 * The input comes one character at a time from the caller's get, and at
 * most one character (the one that ended an item) goes back through unget,
 * so the same engine reads a string and a stream. An input item is the
 * longest sequence of characters, within the width, that is or begins a
 * matching sequence; if it is not one, the directive fails.
 *
 * Integers are accumulated in 32 bits by shifts and adds (no long multiply
 * helper); floating conversions feed their digits to k_dec, the exact
 * conversion strtod uses, which rounds straight to a float or a double. No
 * -fpc helper is linked. No static storage of its own (k_dec has some), so
 * the engine is reentrant except for its floating conversions. */

#include <errno.h>
#include <stdio.h>
#include "scan.h"
#include "kdec.h"

typedef unsigned short u16;
typedef unsigned long u32;

#define NONE  (-2)              /* no character read: the width ran out */
#define UNLIM 0xFFFFu           /* no width given */

struct in {
    __k16_get get;
    __k16_unget unget;
    void *ctx;
    long count;                 /* characters read, for %n */
    int eof;                    /* the input has ended: never read again */
};

static int next(struct in *in)
{
    int c;

    if (in->eof)
        return EOF;
    c = in->get(in->ctx);
    if (c == EOF)
        in->eof = 1;
    else
        in->count++;
    return c;
}

static void back(struct in *in, int c)
{
    if (c >= 0) {
        in->unget(in->ctx, c);
        in->count--;
    }
}

/* The next character of an item of width *w, or NONE when it is used up. */
static int rd(struct in *in, unsigned *w)
{
    if (*w == 0)
        return NONE;
    if (*w != UNLIM)
        (*w)--;
    return next(in);
}

static int space(int c)
{
    return c == ' ' || (c >= 9 && c <= 13);
}

#define lower(c) ((c) | 32)

/* Skip white space; returns 0 at the end of the input. */
static int skipws(struct in *in)
{
    int c;

    do
        c = next(in);
    while (space(c));
    back(in, c);
    return c != EOF;
}

static int digval(int c)
{
    if (c >= '0' && c <= '9')
        return c - '0';
    c = lower(c);
    if (c >= 'a' && c <= 'f')
        return c - 'a' + 10;
    return 99;
}

/* An integer in BASE (0: as a C constant, 8, 10 or 16), signed or not;
 * returns 0 if the item is not a matching sequence. The value is as strtol
 * (sgn) or strtoul gives it: out of range, the nearest limit and ERANGE. */
static int scanint(struct in *in, unsigned w, int base, int sgn, u32 *val)
{
    int c, neg = 0, any = 0, ovf = 0, d;
    u32 v = 0, lim;

    c = rd(in, &w);
    if (c == '+' || c == '-') {
        neg = c == '-';
        c = rd(in, &w);
    }
    if ((base == 0 || base == 16) && c == '0') {
        any = 1;
        c = rd(in, &w);
        if (lower(c) == 'x') {
            base = 16;
            any = 0;            /* "0x" needs a hex digit */
            c = rd(in, &w);
        } else if (base == 0)
            base = 8;
    }
    if (base == 0)
        base = 10;
    lim = base == 10 ? 429496729uL : base == 8 ? 0x1FFFFFFFuL : 0x0FFFFFFFuL;
    while ((d = digval(c)) < base) {
        any = 1;
        if (v > lim || (base == 10 && v == lim && d > 5))
            ovf = 1;
        else if (base == 10)
            v = (v << 3) + (v << 1) + d;
        else
            v = (v << (base == 8 ? 3 : 4)) + d;
        c = rd(in, &w);
    }
    back(in, c);
    if (!any)
        return 0;
    if (sgn) {
        if (ovf || v > (neg ? 0x80000000uL : 0x7FFFFFFFuL)) {
            errno = ERANGE;
            v = neg ? 0x80000000uL : 0x7FFFFFFFuL;
            neg = 0;
        }
    } else if (ovf) {
        errno = ERANGE;
        v = 0xFFFFFFFFuL;
        neg = 0;
    }
    *val = neg ? 0 - v : v;
    return 1;
}

/* Does the input continue with the letters S (any case)? */
static int word(struct in *in, unsigned *w, const char *s)
{
    int c;

    for (; *s; s++) {
        c = rd(in, w);
        if (lower(c) != *s) {
            back(in, c);
            return 0;
        }
    }
    return 1;
}

#if defined(__COMPACT__) || defined(__LARGE__)
#define PTRPARTS 2              /* segment:offset */
#else
#define PTRPARTS 1
#endif

/* A pointer as %p writes it (docs/spec/fmt.md): 1 to 4 hex digits, and in
 * the compact and large models a colon and 1 to 4 more (segment:offset).
 * A part ends at its 4th digit: the last part reads nothing after it, and
 * the first reads only its colon. Returns 0 if the item is not a matching
 * sequence. */
static int scanptr(struct in *in, unsigned w, u16 *seg, u16 *off)
{
    int c, d, n, part;
    u16 v;

    *seg = 0;
    for (part = PTRPARTS; part; part--) {
        v = 0;
        n = 0;
        c = rd(in, &w);
        while ((d = digval(c)) < 16) {
            v = (v << 4) | d;
            if (++n == 4)
                break;
            c = rd(in, &w);
        }
        if (n == 0) {
            back(in, c);
            return 0;
        }
        if (part == 2) {
            if (n == 4)
                c = rd(in, &w);
            if (c != ':') {
                back(in, c);
                return 0;
            }
            *seg = v;
        } else {
            if (n < 4)
                back(in, c);
            *off = v;
        }
    }
    return 1;
}

#define F_NUM 0
#define F_INF 1
#define F_NAN 2

/* A floating number as strtod reads it (docs/spec/conv.md), digits fed to
 * k_dec; *kind says which form. Returns 0 if not a matching sequence. */
static int scanflt(struct in *in, unsigned w, int *neg, long *ex, int *kind)
{
    int c, any = 0, pt = 0, sg = 0;
    long v = 0;

    *neg = 0;
    *ex = 0;
    c = rd(in, &w);
    if (c == '+' || c == '-') {
        *neg = c == '-';
        c = rd(in, &w);
    }
    if (lower(c) == 'i') {
        *kind = F_INF;
        if (!word(in, &w, "nf"))
            return 0;
        c = rd(in, &w);
        if (lower(c) != 'i') {
            back(in, c);
            return 1;
        }
        return word(in, &w, "nity");
    }
    if (lower(c) == 'n') {
        *kind = F_NAN;
        if (!word(in, &w, "an"))
            return 0;
        c = rd(in, &w);
        if (c != '(') {
            back(in, c);
            return 1;
        }
        do
            c = rd(in, &w);
        while (digval(c) < 10 || c == '_' || (lower(c) >= 'a' && lower(c) <= 'z'));
        if (c == ')')
            return 1;
        back(in, c);
        return 0;
    }
    *kind = F_NUM;
    __kitchen16_dec_start();
    for (;;) {
        if (c >= '0' && c <= '9') {
            any = 1;
            __kitchen16_dec_digit(c - '0', pt);
        } else if (c == '.' && !pt)
            pt = 1;
        else
            break;
        c = rd(in, &w);
    }
    if (!any) {
        back(in, c);
        return 0;
    }
    if (lower(c) == 'e') {
        c = rd(in, &w);
        if (c == '+' || c == '-') {
            sg = c == '-';
            c = rd(in, &w);
        }
        if (c < '0' || c > '9') {
            back(in, c);
            return 0;
        }
        while (c >= '0' && c <= '9') {
            if (v < 100000000L)
                v = (v << 3) + (v << 1) + (c - '0');
            c = rd(in, &w);
        }
        *ex = sg ? -v : v;
    }
    back(in, c);
    return 1;
}

#define M_NONE 0
#define M_H    1
#define M_L    2
#define M_LD   3

int __cdecl __kitchen16_scan(__k16_get get, __k16_unget unget, void *ctx,
                             const char *format, va_list ap)
{
    struct in in;
    const unsigned char *f = (const unsigned char *)format;
    unsigned char set[32];
    unsigned w, i;
    int c, fc, sup, mod, n = 0, conv = 0, ok, neg, kind, base, isneg, prev;
    long ex;
    u32 val;
    char *s;

    in.get = get;
    in.unget = unget;
    in.ctx = ctx;
    in.count = 0;
    in.eof = 0;

    while ((fc = *f) != 0) {
        if (space(fc)) {
            while (space(*f))
                f++;
            skipws(&in);
            continue;
        }
        if (fc != '%') {
            f++;
            c = next(&in);
            if (c == EOF)
                goto input;
            if (c != fc) {
                back(&in, c);
                return n;
            }
            continue;
        }

        /* a conversion specification */
        f++;
        sup = 0;
        if (*f == '*') {
            sup = 1;
            f++;
        }
        w = 0;
        ok = 0;
        while (*f >= '0' && *f <= '9') {
            /* saturate at 32767 before the product can pass it (and
             * wrap: 6553 * 10 + 6 is 0 in 16 bits) */
            ok = 1;
            if (w > 3276u || (w == 3276u && *f > '7'))
                w = 32767u;
            else
                w = w * 10 + (*f - '0');
            f++;
        }
        if (!ok || w == 0)
            w = UNLIM;
        mod = M_NONE;
        if (*f == 'h')
            mod = M_H;
        else if (*f == 'l')
            mod = M_L;
        else if (*f == 'L')
            mod = M_LD;
        if (mod)
            f++;
        fc = *f++;

        switch (fc) {
        case 'n':
            if (!sup) {
                if (mod == M_L)
                    *va_arg(ap, long *) = in.count;
                else if (mod == M_H)
                    *va_arg(ap, short *) = (short)in.count;
                else
                    *va_arg(ap, int *) = (int)in.count;
            }
            continue;

        case '%':
            if (sup || ok || mod)
                return n;       /* the whole specification must be %% */
            if (!skipws(&in))
                goto input;
            c = next(&in);
            if (c != '%') {
                back(&in, c);
                return n;
            }
            continue;

        case 'c':
            if (mod == M_L)
                return n;
            if (w == UNLIM)
                w = 1;
            s = sup ? 0 : va_arg(ap, char *);
            for (i = 0; i < w; i++) {
                c = next(&in);
                if (c == EOF) {
                    if (i == 0)
                        goto input;
                    return n;
                }
                if (s)
                    *s++ = (char)c;
            }
            break;

        case 's':
            if (mod == M_L)
                return n;
            if (!skipws(&in))
                goto input;
            s = sup ? 0 : va_arg(ap, char *);
            while ((c = rd(&in, &w)) >= 0 && !space(c)) {
                if (s)
                    *s++ = (char)c;
            }
            back(&in, c);
            if (s)
                *s = 0;
            break;

        case '[':
            if (mod == M_L)
                return n;
            isneg = *f == '^';
            if (isneg)
                f++;
            for (i = 0; i < 32; i++)
                set[i] = 0;
            prev = -1;
            if (*f == ']') {
                set[']' >> 3] |= 1 << (']' & 7);
                prev = ']';
                f++;
            }
            while ((c = *f) != ']') {
                if (c == 0)
                    return n;   /* no closing ]: an invalid specification */
                f++;
                if (c == '-' && prev >= 0 && *f != ']' && *f != 0 && prev <= *f) {
                    for (i = prev; i <= *f; i++)
                        set[i >> 3] |= 1 << (i & 7);
                } else
                    set[c >> 3] |= 1 << (c & 7);
                prev = c;
            }
            f++;
            if (isneg)
                for (i = 0; i < 32; i++)
                    set[i] = ~set[i];
            s = sup ? 0 : va_arg(ap, char *);
            i = 0;
            while ((c = rd(&in, &w)) >= 0 && (set[c >> 3] & (1 << (c & 7)))) {
                i = 1;
                if (s)
                    *s++ = (char)c;
            }
            back(&in, c);
            if (!i) {
                if (c == EOF)
                    goto input;
                return n;
            }
            if (s)
                *s = 0;
            break;

        case 'd':
        case 'i':
        case 'o':
        case 'u':
        case 'x':
        case 'X':
            if (!skipws(&in))
                goto input;
            base = fc == 'd' || fc == 'u' ? 10 : fc == 'i' ? 0 : fc == 'o' ? 8 : 16;
            if (!scanint(&in, w, base, fc == 'd' || fc == 'i', &val))
                return n;
            if (!sup) {
                /* the argument's own type: signed for d and i */
                if (fc == 'd' || fc == 'i') {
                    if (mod == M_L)
                        *va_arg(ap, long *) = (long)val;
                    else if (mod == M_H)
                        *va_arg(ap, short *) = (short)val;
                    else
                        *va_arg(ap, int *) = (int)val;
                } else {
                    if (mod == M_L)
                        *va_arg(ap, unsigned long *) = val;
                    else if (mod == M_H)
                        *va_arg(ap, unsigned short *) = (unsigned short)val;
                    else
                        *va_arg(ap, unsigned *) = (unsigned)val;
                }
            }
            break;

        case 'p':
            if (!skipws(&in))
                goto input;
            {
                u16 seg, off;

                if (!scanptr(&in, w, &seg, &off))
                    return n;
                if (!sup) {
                    /* built in a union with the pointer's own type, as
                     * fmt's %p takes it apart, and stored as a void * */
                    union {
                        void *p;
                        u16 w[2];
                    } u;

                    u.w[0] = off;
#if PTRPARTS == 2
                    u.w[1] = seg;
#endif
                    *va_arg(ap, void **) = u.p;
                }
            }
            break;

        case 'e':
        case 'E':
        case 'f':
        case 'g':
        case 'G':
            if (!skipws(&in))
                goto input;
            if (!scanflt(&in, w, &neg, &ex, &kind))
                return n;
            if (!sup) {
                /* the argument is fetched as its own type, float * or
                 * double *; the result is written as its IEEE bits, a
                 * word at a time, as k_dec builds them (no floating-point
                 * operation, and no copy) */
                int flt = mod != M_L && mod != M_LD;
                u16 *q = flt ? (u16 *)va_arg(ap, float *) : (u16 *)va_arg(ap, double *);

                if (kind == F_NUM) {
                    __kitchen16_dec_end(neg, ex, flt, q);
                } else {
                    u16 hi = kind == F_INF ? (flt ? 0x7F80u : 0x7FF0u)
                                           : (flt ? 0x7FC0u : 0x7FF8u);

                    if (neg)
                        hi |= 0x8000u;
                    q[0] = 0;
                    if (flt) {
                        q[1] = hi;
                    } else {
                        q[1] = q[2] = 0;
                        q[3] = hi;
                    }
                }
            }
            break;

        default:
            /* unsupported, or a format that ends here */
            return n;
        }
        conv = 1;
        if (!sup)
            n++;
    }
    return n;

input:
    return conv ? n : EOF;
}

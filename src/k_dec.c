/* k_dec: the exact decimal to binary conversion of strtod and the scanf
 * family (kdec.h; docs/spec/conv.md, scan.md).
 *
 * The digits are kept in a big integer M (at most 800 of them, plus one
 * more digit 1 standing for any non-zero digit beyond them, which can only
 * break a tie) with a decimal exponent E: the value is M * 10**E = M * 5**E
 * * 2**E. That is a quotient A / B of two big integers times a power of two
 * (E >= 0: A = M * 5**E, B = 1; E < 0: A = M, B = 5**-E). A and B are
 * shifted to the same bit length, the quotient is developed to 56 bits by
 * restoring division, with the remainder as a sticky bit, and rounded to 53
 * bits (a double) or 24 (a float), or to fewer in the subnormal range, ties
 * to even. The result is built from words: no floating-point operation is
 * used, so no helper is linked. A float is rounded once, from the decimal,
 * not through a double. Static storage: two big integers of 336 bytes and
 * the state of the digits. Not reentrant. */

#include <errno.h>
#include "kdec.h"

#define NW   168                /* words of a big integer: 2,688 bits */
#define MAXD 800                /* significant digits kept */

typedef unsigned short u16;
typedef unsigned long u32;

struct big {
    unsigned n;                 /* words in use; w[n-1] != 0 */
    u16 w[NW];
};
#define BP struct big __near *

static struct big X, Y;
#define PX ((BP)&X)
#define PY ((BP)&Y)

/* b = b * 10**n + add (f == 0) or b * 5**n + add (f == 1); n <= 4 or 6. */
static void mulp(BP b, int f, int n, u16 add)
{
    u32 t;
    u16 carry = add;
    unsigned i;
    int j;

    for (i = 0; i < b->n; i++) {
        t = b->w[i];
        if (f) {
            for (j = n; j; j--)
                t = (t << 2) + t;
        } else {
            for (j = n; j; j--)
                t = (t << 3) + (t << 1);
        }
        t += carry;
        b->w[i] = (u16)t;
        carry = (u16)(t >> 16);
    }
    if (carry)
        b->w[b->n++] = carry;
}

static unsigned bitlen(BP b)
{
    unsigned n = b->n, k = 0;
    u16 top;

    if (!n)
        return 0;
    top = b->w[n - 1];
    while (top) {
        k++;
        top >>= 1;
    }
    return (n - 1) * 16 + k;
}

static void shl(BP b, unsigned s)
{
    unsigned ws = s >> 4, bs = s & 15, i, n = b->n;
    u16 hi;

    if (!n)
        return;
    if (bs) {
        hi = b->w[n - 1] >> (16 - bs);
        for (i = n - 1; i; i--)
            b->w[i] = (b->w[i] << bs) | (b->w[i - 1] >> (16 - bs));
        b->w[0] <<= bs;
        if (hi)
            b->w[n++] = hi;
    }
    if (ws) {
        for (i = n; i--;)
            b->w[i + ws] = b->w[i];
        for (i = 0; i < ws; i++)
            b->w[i] = 0;
        n += ws;
    }
    b->n = n;
}

static void shl1(BP b)
{
    unsigned i, n = b->n;
    u16 c = 0, v;

    for (i = 0; i < n; i++) {
        v = b->w[i];
        b->w[i] = (v << 1) | c;
        c = v >> 15;
    }
    if (c)
        b->w[b->n++] = 1;
}

/* a >= b? */
static int ge(BP a, BP b)
{
    unsigned i;

    if (a->n != b->n)
        return a->n > b->n;
    for (i = a->n; i--;)
        if (a->w[i] != b->w[i])
            return a->w[i] > b->w[i];
    return 1;
}

/* a -= b, a >= b */
static void sub(BP a, BP b)
{
    unsigned i, n = a->n;
    u16 x, y, br = 0;

    for (i = 0; i < n; i++) {
        x = a->w[i];
        y = i < b->n ? b->w[i] : 0;
        a->w[i] = x - y - br;
        br = (x < y) || (br && x == y);
    }
    while (n && !a->w[n - 1])
        n--;
    a->n = n;
}

static unsigned nd, nb, wd;     /* digits kept; digits and value not yet in X */
static int sticky;              /* a non-zero digit beyond MAXD */
static long E;                  /* the decimal exponent of the last digit kept */

void __cdecl __kitchen16_dec_start(void)
{
    X.n = 0;
    nd = nb = wd = 0;
    sticky = 0;
    E = 0;
}

void __cdecl __kitchen16_dec_digit(int d, int frac)
{
    if (nd == 0 && d == 0) {
        if (frac)
            E--;
    } else if (nd < MAXD) {
        nd++;
        if (frac)
            E--;
        wd = wd * 10 + d;
        if (++nb == 4) {
            mulp(PX, 0, 4, wd);
            nb = 0;
            wd = 0;
        }
    } else {
        if (!frac)
            E++;
        if (d)
            sticky = 1;
    }
}

#define SIGN(neg) ((neg) ? 0x8000u : 0u)

/* The result: an infinity (inf nonzero) or a zero, with errno ERANGE. */
static void range(int neg, int flt, int inf, u16 *out)
{
    X.n = 0;
    errno = ERANGE;
    out[0] = 0;
    if (flt) {
        out[1] = (inf ? 0x7F80u : 0) | SIGN(neg);
    } else {
        out[1] = out[2] = 0;
        out[3] = (inf ? 0x7FF0u : 0) | SIGN(neg);
    }
}

void __cdecl __kitchen16_dec_end(int neg, long ex, int flt, unsigned short *out)
{
    unsigned bl, la, lb, t, r, guard, low, inexact, top;
    int i, pp, e2, we, emin;
    long dp;
    u16 qw[4];

    E += ex;
    if (nd == 0) {
        out[0] = out[1] = 0;
        if (flt) {
            out[1] = SIGN(neg);
        } else {
            out[2] = 0;
            out[3] = SIGN(neg);
        }
        return;
    }
    if (sticky) {
        if (nb == 4) {
            mulp(PX, 0, 4, wd);
            nb = 0;
            wd = 0;
        }
        wd = wd * 10 + 1;
        nb++;
        E--;
        nd++;
    }
    if (nb)
        mulp(PX, 0, nb, wd);

    /* the decimal point's place: the value is below 10**dp, at least 10**(dp-1) */
    dp = (long)nd + E;
    if (dp >= (flt ? 40 : 310)) {
        range(neg, flt, 1, out);
        return;
    }
    if (dp <= (flt ? -47 : -325)) {
        range(neg, flt, 0, out);
        return;
    }

    /* X = M; Y = 1; then multiply X (E >= 0) or Y (E < 0) by 5**|E| */
    Y.w[0] = 1;
    Y.n = 1;
    pp = (int)E;
    {
        BP m = E >= 0 ? PX : PY;
        int k = E >= 0 ? (int)E : (int)-E;

        for (; k >= 6; k -= 6)
            mulp(m, 1, 6, 0);
        if (k)
            mulp(m, 1, k, 0);
    }

    la = bitlen(PX);
    lb = bitlen(PY);
    if (la > lb) {
        t = la - lb;
        shl(PY, t);
        pp += (int)t;
    } else if (lb > la) {
        t = lb - la;
        shl(PX, t);
        pp -= (int)t;
    }

    qw[0] = qw[1] = qw[2] = qw[3] = 0;
    for (i = 0; i < 56; i++) {
        qw[3] = (qw[3] << 1) | (qw[2] >> 15);
        qw[2] = (qw[2] << 1) | (qw[1] >> 15);
        qw[1] = (qw[1] << 1) | (qw[0] >> 15);
        qw[0] <<= 1;
        if (ge(PX, PY)) {
            sub(PX, PY);
            qw[0] |= 1;
        }
        shl1(PX);
    }
    low = X.n != 0;             /* the remainder: sticky */
    X.n = 0;

    bl = 0;
    for (i = 3; i >= 0; i--)
        if (qw[i]) {
            t = qw[i];
            bl = i * 16;
            while (t) {
                bl++;
                t >>= 1;
            }
            break;
        }
    /* e2: the exponent of the leading bit; we: of the last bit kept */
    e2 = (int)bl - 1 + pp - 55;
    if (e2 > (flt ? 127 : 1023)) {
        range(neg, flt, 1, out);
        return;
    }
    emin = flt ? -149 : -1074;
    we = e2 - (flt ? 23 : 52);
    if (we < emin)
        we = emin;
    r = (unsigned)(we - (pp - 55));
    if (r > 64)
        r = 64;
    guard = 0;
    while (r--) {
        low |= guard;
        guard = qw[0] & 1;
        qw[0] = (qw[0] >> 1) | (qw[1] << 15);
        qw[1] = (qw[1] >> 1) | (qw[2] << 15);
        qw[2] = (qw[2] >> 1) | (qw[3] << 15);
        qw[3] >>= 1;
    }
    inexact = guard | low;
    if (guard && (low || (qw[0] & 1)))
        if (++qw[0] == 0 && ++qw[1] == 0 && ++qw[2] == 0)
            ++qw[3];
    /* the biased exponent less one goes on top of the significand, whose
     * leading 1, if it has one, makes it right; a carry out of rounding
     * moves to the next binade, or to infinity */
    if (flt) {
        top = qw[1] + (u16)((we - emin) << 7);
        if (top >= 0x7F80u) {
            range(neg, flt, 1, out);
            return;
        }
        if (inexact && top < 0x0080u)
            errno = ERANGE;
        out[0] = qw[0];
        out[1] = top | SIGN(neg);
    } else {
        top = qw[3] + (u16)((we - emin) << 4);
        if (top >= 0x7FF0u) {
            range(neg, flt, 1, out);
            return;
        }
        if (inexact && top < 0x0010u)
            errno = ERANGE;
        out[0] = qw[0];
        out[1] = qw[1];
        out[2] = qw[2];
        out[3] = top | SIGN(neg);
    }
}

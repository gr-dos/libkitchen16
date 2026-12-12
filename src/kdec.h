/* kdec.h - the exact decimal to binary conversion that strtod and the scanf
 * family share (k_dec.c; docs/spec/conv.md and scan.md). Private to the
 * library.
 *
 * A caller recognises the syntax itself and feeds the significand to the
 * accumulator digit by digit, so that a number of any length, read from a
 * string or from a stream, converts in the same bounded memory:
 *
 *   __kitchen16_dec_start();
 *   for each digit d (0 to 9), frac nonzero after the point:
 *       __kitchen16_dec_digit(d, frac);
 *   __kitchen16_dec_end(neg, exponent, flt, out);
 *
 * The state is static (two big integers), so the conversion is not
 * reentrant; a conversion that is abandoned after dec_start needs no
 * clean-up, since dec_start resets it. */

#ifndef _LIBKITCHEN16_KDEC_H
#define _LIBKITCHEN16_KDEC_H

#include <_libc16.h>

void __cdecl __kitchen16_dec_start(void);
void __cdecl __kitchen16_dec_digit(int d, int frac);

/* Round the digits times 10**ex (ex is the value of the exponent written,
 * clamped by the caller to +-100,000,000) to the nearest double (flt 0:
 * out[0..3], bits 15..0 first) or float (flt nonzero: out[0..1]), ties to
 * even, with the sign given; sets errno to ERANGE on overflow, on a non-zero
 * value that rounds to zero and on an inexact subnormal result. */
void __cdecl __kitchen16_dec_end(int neg, long ex, int flt, unsigned short *out);

#endif

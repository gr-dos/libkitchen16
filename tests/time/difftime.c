/* difftime (docs/spec/time.md) on pairs that reach every case: equal
 * times, both orders, the ends of time_t, and differences that need all 33
 * bits. The expected results are the exact differences, as the bits of a
 * double (bits 15..0 first), computed on the host; the program compares
 * bits, so it does no floating-point operation of its own. It includes
 * libc16's <time.h> first, then libkitchen16's part. */

#include <time.h>
#include <kitchen16/time.h>
#include "check.h"

static const struct {
    time_t t1, t0;
    unsigned short w[4];
} cases[] = {
    { 0L, 0L, { 0x0000, 0x0000, 0x0000, 0x0000 } },
    { 1L, 0L, { 0x0000, 0x0000, 0x0000, 0x3FF0 } },
    { 0L, 1L, { 0x0000, 0x0000, 0x0000, 0xBFF0 } },
    { -1L, 0L, { 0x0000, 0x0000, 0x0000, 0xBFF0 } },
    { 0L, -1L, { 0x0000, 0x0000, 0x0000, 0x3FF0 } },
    { 1000L, 999L, { 0x0000, 0x0000, 0x0000, 0x3FF0 } },
    { 999L, 1000L, { 0x0000, 0x0000, 0x0000, 0xBFF0 } },
    { 2147483647L, 0L, { 0x0000, 0xFFC0, 0xFFFF, 0x41DF } },
    { 0L, 2147483647L, { 0x0000, 0xFFC0, 0xFFFF, 0xC1DF } },
    { (-2147483647L - 1), 0L, { 0x0000, 0x0000, 0x0000, 0xC1E0 } },
    { 0L, (-2147483647L - 1), { 0x0000, 0x0000, 0x0000, 0x41E0 } },
    { 2147483647L, (-2147483647L - 1), { 0x0000, 0xFFE0, 0xFFFF, 0x41EF } },
    { (-2147483647L - 1), 2147483647L, { 0x0000, 0xFFE0, 0xFFFF, 0xC1EF } },
    { 2147483647L, 2147483647L, { 0x0000, 0x0000, 0x0000, 0x0000 } },
    { (-2147483647L - 1), (-2147483647L - 1), { 0x0000, 0x0000, 0x0000, 0x0000 } },
    { 2147483647L, -1L, { 0x0000, 0x0000, 0x0000, 0x41E0 } },
    { -1L, 2147483647L, { 0x0000, 0x0000, 0x0000, 0xC1E0 } },
    { (-2147483647L - 1), 1L, { 0x0000, 0x0020, 0x0000, 0xC1E0 } },
    { 1L, (-2147483647L - 1), { 0x0000, 0x0020, 0x0000, 0x41E0 } },
    { 1765411200L, 946684800L, { 0x0000, 0x0000, 0x6663, 0x41C8 } },
    { 946684800L, 1765411200L, { 0x0000, 0x0000, 0x6663, 0xC1C8 } },
    { 65536L, 65535L, { 0x0000, 0x0000, 0x0000, 0x3FF0 } },
    { 65535L, 65536L, { 0x0000, 0x0000, 0x0000, 0xBFF0 } },
    { -65536L, 65536L, { 0x0000, 0x0000, 0x0000, 0xC100 } },
    { 123456789L, -987654321L, { 0x0000, 0x7180, 0x8E8D, 0x41D0 } },
    { -987654321L, 123456789L, { 0x0000, 0x7180, 0x8E8D, 0xC1D0 } },
    { 32767L, -32768L, { 0x0000, 0x0000, 0xFFE0, 0x40EF } },
    { 16777216L, 0L, { 0x0000, 0x0000, 0x0000, 0x4170 } },
    { 16777217L, 0L, { 0x0000, 0x1000, 0x0000, 0x4170 } },
    { -16777217L, 1L, { 0x0000, 0x2000, 0x0000, 0xC170 } },
};

int main(void)
{
    union { double d; unsigned short w[4]; } u;
    unsigned i;

    for (i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        u.d = difftime(cases[i].t1, cases[i].t0);
        check(u.w[0] == cases[i].w[0] && u.w[1] == cases[i].w[1]
              && u.w[2] == cases[i].w[2] && u.w[3] == cases[i].w[3], i);
    }
    return done();
}

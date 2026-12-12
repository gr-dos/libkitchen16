/* difftime (docs/spec/time.md): t1 - t0 in seconds. The difference of two
 * longs needs 33 bits, so it is taken as a magnitude in unsigned long, which
 * holds it exactly, and converted once (__U4FD); the sign is applied after,
 * so the result is exact for every pair. */

#include <kitchen16/time.h>

double __cdecl difftime(time_t t1, time_t t0)
{
    if (t1 >= t0)
        return (double)((unsigned long)t1 - (unsigned long)t0);
    return -(double)((unsigned long)t0 - (unsigned long)t1);
}

/* Calls sscanf with %lf: the exact conversion is linked, and no -fpc
 * helper, since the double is built from its bits (tests/scan/members). */

#include <kitchen16.h>
#include "check.h"

int main(void)
{
    union { double d; unsigned short w[4]; } u;

    CHECK(sscanf("1.5", "%lf", &u.d) == 1);
    CHECK(u.w[3] == 0x3FF8 && u.w[2] == 0 && u.w[1] == 0 && u.w[0] == 0);
    return done();
}

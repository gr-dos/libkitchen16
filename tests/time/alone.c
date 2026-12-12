/* <kitchen16/time.h> alone declares time_t and difftime. */

#include <kitchen16/time.h>
#include "check.h"

int main(void)
{
    union { double d; unsigned short w[4]; } u;
    time_t t = 5;

    u.d = difftime(t, 2);
    CHECK(u.w[3] == 0x4008 && u.w[2] == 0 && u.w[1] == 0 && u.w[0] == 0);
    return done();
}

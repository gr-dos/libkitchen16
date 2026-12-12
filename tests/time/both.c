/* libkitchen16's part before libc16's <time.h>, and <kitchen16.h> after
 * both: the declarations agree, and time_t is declared once. */

#include <kitchen16/time.h>
#include <stdio.h>
#include <time.h>
#include <kitchen16.h>
#include "check.h"

int main(void)
{
    union { double d; unsigned short w[4]; } u;

    u.d = difftime((time_t)0, (time_t)4);
    CHECK(u.w[3] == 0xC010 && u.w[2] == 0 && u.w[1] == 0 && u.w[0] == 0);
    return done();
}

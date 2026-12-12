/* The standard headers with -DLIBC16_KITCHEN16, and nothing of
 * libkitchen16's called: the opt-in links nothing either. */

#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "check.h"

int main(void)
{
    CHECK(1);           /* check.h's own function, which calls nothing */
    return done();
}

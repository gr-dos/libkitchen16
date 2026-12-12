/* <kitchen16.h> included, and nothing of it called: declarations alone
 * link nothing. members: c16:cstart only, no libkitchen16 member. */

#include <kitchen16.h>
#include "check.h"

int main(void)
{
    CHECK(1);           /* check.h's own function, which calls nothing */
    return done();
}

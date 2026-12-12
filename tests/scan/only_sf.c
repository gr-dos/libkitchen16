/* Calls scanf and nothing else of the family (tests/scan/members). */

#include <kitchen16.h>
#include "check.h"

int main(void)
{
    int n = 0;

    CHECK(scanf("%d", &n) == EOF);
    return done();
}

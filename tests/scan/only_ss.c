/* Calls sscanf with integer and string conversions only, and nothing else
 * of libkitchen16's: what it links (tests/scan/members) is what any sscanf
 * program pays, since the engine cannot tell at link time that no floating
 * conversion is used. */

#include <kitchen16.h>
#include "check.h"

int main(void)
{
    int n = 0;
    char s[8], c = 0, t[8];

    CHECK(sscanf("12 ab x yz", "%d %s %c %[a-z]", &n, s, &c, t) == 4);
    return done();
}

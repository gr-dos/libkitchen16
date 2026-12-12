/* Calls fscanf and nothing else of the family: the engine, vfscanf,
 * fscanf, and libc16's fgetc and ungetc (tests/scan/members). */

#include <kitchen16.h>
#include "check.h"

int main(void)
{
    int n = 0;

    CHECK(fscanf(stdin, "%d", &n) == EOF);
    return done();
}

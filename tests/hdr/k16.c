/* <kitchen16.h> alone, as programs have always used it: every function of
 * every part is declared, and libc16's <stdio.h> comes with it. */

#include <kitchen16.h>
#include "check.h"
#define T_STDIO
#define T_STDLIB
#define T_TIME
#include "lib.h"

int main(void)
{
    use_stdio();
    use_stdlib();
    use_time();
    return done();
}

/* <kitchen16.h> together with the parts and the standard headers, in an
 * order that puts parts before and after it: the declarations agree, and
 * each is made once. */

#include <kitchen16/stdlib.h>
#include <kitchen16/time.h>
#include <stdlib.h>
#include <kitchen16.h>
#include <time.h>
#include <kitchen16/stdio.h>
#include <stdio.h>
#include <kitchen16/stdlib.h>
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

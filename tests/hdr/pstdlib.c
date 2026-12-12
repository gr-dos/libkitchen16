/* <kitchen16/stdlib.h> alone: strtod and atof, and nothing of <stdio.h> -
 * the point of the split (issue #9): libc16's <stdlib.h> can include this
 * part without bringing in <stdio.h>. */

#include <kitchen16/stdlib.h>

#if defined(_LIBC16_STDIO_H) || defined(_LIBKITCHEN16_STDIO_H) || defined(_LIBC16_STDLIB_H)
#error <kitchen16/stdlib.h> includes more than its part
#endif

#include "check.h"
#define T_STDLIB
#include "lib.h"

int main(void)
{
    use_stdlib();
    return done();
}

/* <kitchen16/stdio.h> alone: the printf and scanf families, with libc16's
 * <stdio.h>; not the other parts, nor <stdlib.h>. */

#include <kitchen16/stdio.h>

#if defined(_LIBKITCHEN16_STDLIB_H) || defined(_LIBKITCHEN16_TIME_H) || defined(_LIBC16_STDLIB_H)
#error <kitchen16/stdio.h> includes more than its part
#endif

#include "check.h"
#define T_STDIO
#include "lib.h"

int main(void)
{
    use_stdio();
    return done();
}

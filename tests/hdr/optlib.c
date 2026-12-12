/* <stdlib.h> alone with -DLIBC16_KITCHEN16: strtod and atof are declared,
 * and <stdio.h> is not brought in. */

#include <stdlib.h>

#if defined(_LIBC16_STDIO_H) || defined(_LIBKITCHEN16_STDIO_H)
#error <stdlib.h> with LIBC16_KITCHEN16 brings in <stdio.h>
#endif

#include "check.h"
#define T_STDLIB
#include "lib.h"

int main(void)
{
    use_stdlib();
    return done();
}

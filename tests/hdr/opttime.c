/* <time.h> alone with -DLIBC16_KITCHEN16: difftime is declared, and
 * neither <stdio.h> nor <stdlib.h> is brought in. */

#include <time.h>

#if defined(_LIBC16_STDIO_H) || defined(_LIBC16_STDLIB_H) || defined(_LIBKITCHEN16_STDIO_H) || defined(_LIBKITCHEN16_STDLIB_H)
#error <time.h> with LIBC16_KITCHEN16 brings in more
#endif

#include "check.h"
#define T_TIME
#include "lib.h"

int main(void)
{
    use_time();
    return done();
}

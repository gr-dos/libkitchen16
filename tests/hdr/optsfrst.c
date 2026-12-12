/* With -DLIBC16_KITCHEN16, each standard header before its part:
 * <stdio.h> then <kitchen16/stdio.h> (a no-op: the standard header has
 * included it), and so on; after each pair, nothing of the next. */

#include <stdio.h>
#include <kitchen16/stdio.h>
#if defined(_LIBC16_STDLIB_H) || defined(_LIBKITCHEN16_STDLIB_H) || defined(_LIBKITCHEN16_TIME_H)
#error <stdio.h> and <kitchen16/stdio.h> bring in more
#endif
#include <stdlib.h>
#include <kitchen16/stdlib.h>
#if defined(_LIBKITCHEN16_TIME_H)
#error <stdlib.h> and <kitchen16/stdlib.h> bring in <time.h>'s part
#endif
#include <time.h>
#include <kitchen16/time.h>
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

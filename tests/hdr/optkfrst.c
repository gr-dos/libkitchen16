/* With -DLIBC16_KITCHEN16, each part before its standard header:
 * <kitchen16/stdio.h> includes <stdio.h>, which includes the part again (a
 * no-op under the part's guard, already defined) and then the part's
 * declarations follow; then <stdio.h> itself is a no-op. And so on; after
 * each pair, nothing of the next. */

#include <kitchen16/stdio.h>
#include <stdio.h>
#if defined(_LIBC16_STDLIB_H) || defined(_LIBKITCHEN16_STDLIB_H) || defined(_LIBKITCHEN16_TIME_H)
#error <kitchen16/stdio.h> and <stdio.h> bring in more
#endif
#include <kitchen16/stdlib.h>
#include <stdlib.h>
#if defined(_LIBKITCHEN16_TIME_H)
#error <kitchen16/stdlib.h> and <stdlib.h> bring in <time.h>'s part
#endif
#include <kitchen16/time.h>
#include <time.h>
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

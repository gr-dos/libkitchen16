/* Only the standard headers, compiled with -DLIBC16_KITCHEN16 (rules.mk):
 * libc16's <stdio.h>, <stdlib.h> and <time.h> include libkitchen16's parts
 * (gr-dos/libc16#62), so a C90 program needs no other #include. Against a
 * libc16 without the opt-in, rules.mk puts stubs that do what #62 says in
 * front of libc16's headers (README.txt). */

#include <stdio.h>
#include <stdlib.h>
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

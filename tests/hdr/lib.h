/* Calls shared by the tests/hdr programs: one function of each part, each
 * checked by its result, so that a missing or wrong declaration is either a
 * compile error (-wx -we: no implicit declaration) or a failed check. The
 * including program has already included the declarations, by whichever
 * header it tests, and defines T_STDIO, T_STDLIB and T_TIME for the parts
 * it expects (not by the parts' own guards, which would hide a missing
 * declaration). */

#ifdef T_STDIO
static void use_stdio(void)
{
    char buf[16];
    int a = 0;
    va_list *v = 0;     /* <stdarg.h>'s type is there too */

    (void)v;
    CHECK(sprintf(buf, "%d|%s", 42, "x") == 4 && buf[0] == '4' && buf[3] == 'x');
    CHECK(sscanf("17", "%d", &a) == 1 && a == 17);
    CHECK(stdout != 0 && EOF == -1);    /* libc16's <stdio.h> came with it */
}

#endif

#ifdef T_STDLIB
static void use_stdlib(void)
{
    union { double d; unsigned short w[4]; } u;
    char *end;

    u.d = strtod("2.5x", &end);
    CHECK(u.w[3] == 0x4004 && u.w[2] == 0 && u.w[1] == 0 && u.w[0] == 0 && *end == 'x');
    u.d = atof("-1");
    CHECK(u.w[3] == 0xBFF0 && u.w[2] == 0 && u.w[1] == 0 && u.w[0] == 0);
}

#endif

#ifdef T_TIME
static void use_time(void)
{
    union { double d; unsigned short w[4]; } u;
    time_t t = 5;

    u.d = difftime(t, 2);
    CHECK(u.w[3] == 0x4008 && u.w[2] == 0 && u.w[1] == 0 && u.w[0] == 0);
}
#endif

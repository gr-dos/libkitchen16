tests/hdr: <kitchen16.h> and its parts (issue #9)

<kitchen16.h> is split into one part for each standard header it adds to:

  <kitchen16/stdio.h>   the printf and scanf families
  <kitchen16/stdlib.h>  strtod, atof
  <kitchen16/time.h>    difftime

and <kitchen16.h> includes the three, so that a program that includes it
works as before. With LIBC16_KITCHEN16 defined, a libc16 that supports it
(gr-dos/libc16#62) includes each part at the end of its own header, so a
C90 program needs only the standard headers.

Programs are compiled with -wx -we, so a function without a declaration is
an error (W131), and most of the test is that each one compiles; each then
calls one function of each part it expects and checks the result (lib.h).
A program says which parts it expects with T_STDIO, T_STDLIB and T_TIME,
not by the parts' guards, which would hide a missing declaration.

  k16.c      <kitchen16.h> alone
  mixed.c    <kitchen16.h> with the parts and the standard headers, before
             and after it
  pstdio.c   <kitchen16/stdio.h> alone: not the other parts, not <stdlib.h>
  pstdlib.c  <kitchen16/stdlib.h> alone: and not <stdio.h>, which is why
             the header is split
  optin.c    only <stdio.h>, <stdlib.h> and <time.h>, -DLIBC16_KITCHEN16
  optlib.c   only <stdlib.h>, -DLIBC16_KITCHEN16: and not <stdio.h>
  opttime.c  only <time.h>, -DLIBC16_KITCHEN16: and neither of the others
  optsfrst.c -DLIBC16_KITCHEN16: each standard header, then its part
  optkfrst.c -DLIBC16_KITCHEN16: each part, then its standard header;
             both check after each pair that nothing of the next came in
  optmixed.c mixed.c with -DLIBC16_KITCHEN16
  empty.c    <kitchen16.h> and nothing called: links no libkitchen16
             member (members: c16:cstart only)
  optempty.c the same through the standard headers and -DLIBC16_KITCHEN16

The opt-in programs and libc16 before #62. The pinned libc16 (0.07) does
not know LIBC16_KITCHEN16. rules.mk then generates stubs from stub.h.in in
BUILD/MODEL/tests/hdr/libc16-62, one for each of stdio.h, stdlib.h and
time.h: each includes libc16's own header by its path, then, with the
macro, the part, which is what #62 specifies that libc16's headers do; the
stubs come first on the include path. When libc16's <stdio.h> mentions
LIBC16_KITCHEN16, the stubs are not used and the programs are compiled
against libc16's own headers. The choice is made when an object is
compiled.

Whether the parts would fail without the macro is libc16's to test; here,
optin.c compiled without it fails (no va_list, no prototypes), as checked
by hand when the suite was written.

tests/scan: tests of the scanf family (docs/spec/scan.md)

Files
  cases         run by tests/run-dos: NAME STATUS PROGRAM [ARGUMENTS]; every case
                prints "ok" (NAME.expect) and exits 0
  members       the library members each program links (tests/check-members)
  rules.mk      links lib/sdata.obj into the data-driven programs
  gen           Perl generator of data/*.DAT (committed); a model of the spec
                with exact rounding to float and double (Math::BigInt), and a
                self test of the C standard's examples and other known values
  data/*.DAT    the corpus, copied by run-dos to the DOS directory
  data/scanin.txt  standard input of scanin (text, \r\n line ends)
  lib/sdata.c   reads a data file, fills and checks the eight target buffers,
                reports (no floating point)
  scan.c        each line through sscanf and vsscanf
  fscan.c       each line through fscanf and vfscanf on a binary file, and the
                rest of the stream after the call
  scanin.c      scanf and vscanf on standard input
  ptr.c         %p in the model built for: reads back what sprintf writes
  errors.c      a null stream, a stream open for writing, the end of a stream,
                empty formats
  widths.c      widths of 32767 to 20 digits on 33,000 characters, through
                sscanf and fscanf: each reads exactly 32767
  only_*.c      one function each, for the members it links (only_ss: integers
                and strings only; only_sd: %lf, and no -fpc helper)

Data files (one program run each, so a failure names the corpus)
  INT    d i o u x X with no modifier, h and l, on signs, prefixes, the limits
         of int, long and unsigned long and beyond; widths that cut items;
         suppression; 600 random values in every base (fixed seed)
  STR    %s %c %[ with widths, modifiers, every place of ] - and ^ in a
         scanset, random scansets, 500-character items, partial %c at the end,
         widths beyond 16 bits (65536, 65537, ...) that must not wrap
  MISC   white space and ordinary characters, %%, %n, the end of the input in
         every place, items cut short by the end, the width or a mismatching
         character, first and after a completed conversion, EOF and the count after suppressed conversions, invalid
         and unsupported specifications, several conversions in one format
  FLT    every floating specifier and modifier on the syntax corpus of
         tests/conv, widths that cut numbers, long digit strings, the limits
         of float and double
  FLTR   700 random decimals to a double and to a float, and the exact
         midpoints between neighbouring floats in every binade with the values
         just above and below (fixed seed)

Line format: RET USED ERR FORMAT INPUT [TARGET...], single spaces.
  RET     the return value (-1 is EOF)
  USED    the characters of INPUT read and kept; a stream continues after them
  ERR     R if errno must be ERANGE afterwards, - if not (errno is 0 before)
  FORMAT, INPUT
          every byte except ! .. ~ other than backslash and @ is written \xHH
          (lower case hex); a field that is just @ is the empty string
  TARGET  for each pointer the call uses, in order, the bytes it must write
          there in memory order as lower case hex, or . for none. Eight
          pointers are passed; any after the last TARGET must not be written.

Generation
  tests/scan/gen            writes data/*.DAT (about 3 s)

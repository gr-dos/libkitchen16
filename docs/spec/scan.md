# Spec: formatted input (`scan`)

**Members:** `scan` (the engine), one for each of `sscanf`, `vsscanf`, `fscanf`, `vfscanf`, `scanf` and `vscanf`, and `k_dec`, the exact decimal conversion the engine shares with `strtod` (`docs/spec/conv.md`)  
**Header:** `<kitchen16/stdio.h>`, which `<kitchen16.h>` includes  
**Tests:** `tests/scan` (run by `tests/run-dos`)

This is the behavioural spec an implementation is written from (DESIGN.md, decision 6). It does not describe any existing implementation.

## Sources

C89 7.9.6.2 (`fscanf`), 7.9.6.4 (`scanf`) and 7.9.6.6 (`sscanf`); C99 7.19.6.2 for the reading of an input item, the end of file and `inf`/`nan`, and 7.19.6.9, .11 and .14 for the `v` forms; libc16's `docs/spec/stdio.md` (its `FILE`, `fgetc` and `ungetc`); `docs/spec/conv.md` for the syntax and rounding of floating numbers.

## Interface

    int __cdecl sscanf(const char *s, const char *format, ...);
    int __cdecl vsscanf(const char *s, const char *format, va_list ap);
    int __cdecl fscanf(FILE *fp, const char *format, ...);
    int __cdecl vfscanf(FILE *fp, const char *format, va_list ap);
    int __cdecl scanf(const char *format, ...);
    int __cdecl vscanf(const char *format, va_list ap);

All are `__cdecl` (`docs/ABI.md`). `FILE` and `va_list` are libc16's. `sscanf` and `vsscanf` read the string `s` up to its null character, which is the end of the input; `fscanf` and `vfscanf` read the stream `fp`, and `scanf` and `vscanf` read `stdin`. The `v` forms are C99's.

## Behaviour

The format is a sequence of directives, executed in order. Each reads input and stores through the pointer arguments, in order. When a directive fails the function returns; the input after the last character it read and kept is left for the next read.

- **White space** in the format (any run of space, `\t`, `\n`, `\v`, `\f`, `\r`) reads input up to the first character that is not white space, which is left. It never fails, even at the end of the input.
- **An ordinary character** (not `%`, not white space) reads the next character. If it is a different character, the directive fails (a *matching failure*) and the character is left; if the input has ended it fails as an *input failure*.
- **A conversion specification** begins with `%`. After the `%`, in order:
  1. an optional `*`: the conversion is done but nothing is stored, no argument is used, and it is not counted;
  2. an optional **width**: a decimal number, the most characters the conversion reads (after the white space it skips). A width over 32767, of any number of digits, is taken as 32767: it is saturated as it is read, never reduced modulo 2^16 (so `%65536s` and `%65537s` read up to 32767 characters, not any number or 1). A width of 0 is taken as no width;
  3. an optional **length modifier**: `h` (an `int` or `unsigned` target that is a `short`, the same size here), `l` (a `long` or `unsigned long` target for an integer, a `double` for a floating conversion) or `L` (a `double` for a floating conversion, since `long double` is `double`). A modifier on a conversion it does not apply to is ignored (`%hs`, `%Ld`, `%hf`), except `l` with `c`, `s` and `[`, which C99 makes wide: that specification is invalid;
  4. a **conversion specifier**, below.

Every conversion except `[`, `c` and `n` first reads and skips white space, as a white-space directive does; if the input then has ended it is an input failure.

An **input item** is the longest sequence of input characters, no longer than the width, that is a matching sequence for the conversion or the beginning of one. Characters are read one at a time, and the one that shows the item has ended is pushed back: at most one character is ever pushed back, so the item can be longer than its longest matching beginning. If the item is not a matching sequence the directive is a matching failure, and its characters are not given back: `"100ergs"` read by `%f` is the item `100e`, which fails, and leaves `rgs`. (C99 7.19.6.2, footnote 245: some sequences that `strtod` and `strtol` accept are not acceptable to `fscanf`.)

### Conversions

| Specifier | Matches | Argument (with `l`) | Stored |
|---|---|---|---|
| `d` | an optional sign, then decimal digits | `int *` (`long *`) | as `strtol` with base 10 |
| `i` | an optional sign, then a C integer constant: `0x` or `0X` and hex digits, or `0` and octal digits, or decimal digits | `int *` (`long *`) | as `strtol` with base 0 |
| `o` | an optional sign, then octal digits | `unsigned *` (`unsigned long *`) | as `strtoul` with base 8 |
| `u` | an optional sign, then decimal digits | `unsigned *` (`unsigned long *`) | as `strtoul` with base 10 |
| `x`, `X` | an optional sign, an optional `0x` or `0X`, then hex digits (at least one after the `0x`) | `unsigned *` (`unsigned long *`) | as `strtoul` with base 16 |
| `e`, `E`, `f`, `g`, `G` | a floating number, as `strtod` reads one (`docs/spec/conv.md`, "Syntax accepted"): an optional sign, then a decimal number with an optional exponent, `inf` or `infinity`, or `nan` with an optional `(`*n-char-sequence*`)`, in any case. No hexadecimal floats | `float *` (`double *` with `l` or `L`) | the value, rounded once to the target's type |
| `s` | one or more characters that are not white space | `char *` | the characters and a null character |
| `[` | one or more characters of the *scanset*, below | `char *` | the characters and a null character |
| `c` | exactly as many characters as the width (1 if none), white space included | `char *` | the characters, with no null character |
| `n` | nothing; reads no input | `int *` (`long *`) | the number of characters read and kept so far by this call; not counted in the result |
| `p` | a pointer as the `printf` family's `%p` writes it (`docs/spec/fmt.md`): 1 to 4 hex digits in either case, the offset, in the small model; in the compact and large models 1 to 4 hex digits, `:` and 1 to 4 more, the segment and the offset. No sign and no `0x`. An item ends after the 4th digit of a part, so `%p` of `12345` in the small model reads `1234`, and no character is read after the 4th digit of the last part (`feof` stays clear after a full-length pointer at the end of a file); a shorter last part, and a first part with far data, read the character after them | `void **` | the pointer: the offset, and with far data the segment |
| `%` | a `%` | none | nothing; not counted. The whole specification must be `%%`: `%*%`, `%5%` and `%l%` are invalid |

**Integers.** The value is that of the digits in the base, negated if the sign is `-`, computed as `strtol` (`d`, `i`) or `strtoul` (`o`, `u`, `x`) compute it for a `long`: a value out of the `long` range is `LONG_MAX` or `LONG_MIN` (`strtol`), and a magnitude over `ULONG_MAX` is `ULONG_MAX` (`strtoul`, whatever the sign); in both cases `errno` is set to `ERANGE`. A `-` with `strtoul` negates in `unsigned long`, so `%lu` of `-1` is `ULONG_MAX`. Without `l` the `long` is converted to the 16-bit `int` or `unsigned` target by keeping its low 16 bits: `%d` of `40000` stores `-25536`, `%u` of `-1` stores `65535`, and neither sets `errno`. `0x` with no hex digit after it is not a matching sequence: `%x` of `0xg` reads `0x` and fails (the `g` is left).

**Floating numbers.** The value is the correctly rounded value of the decimal number: for a `double` target exactly as `strtod` gives it (the same bits and the same `errno`), for a `float` target rounded **once**, from the decimal, to the nearest `float`, ties to even, with gradual underflow down to `2^-149`. It is not rounded to a `double` first, which could round twice. `errno` is set to `ERANGE` as `strtod` sets it, for the target's type: a value that rounds to `2^128` or more is an infinity (a `float`'s `FLT_MAX` is `3.4028235e38`), a non-zero value that rounds to zero is a zero, and an inexact subnormal result also sets it. An infinity is stored with its sign; a NaN is stored as the quiet NaN with the sign given (`0x7FC00000` for a `float`, `0x7FF8000000000000` for a `double`), whatever its *n-char-sequence*. `1e` and `1e+` are items that fail (the exponent has no digit), and `infinit` fails, though `strtod` would read `1` and `inf` from them.

**The scanset.** The characters after `[` up to the matching `]` are the scanset; with `^` first, the scanset is every character not listed. A `]` right after the `[` or `[^` is listed, not the end. A `-` that is neither the first listed character nor the last, between two characters *a* and *b* with *a* ≤ *b* (as `unsigned char`), lists every character from *a* to *b*; any other `-`, including one between *a* > *b*, is itself listed. So `[a-c-e]` is `a` to `e`, `[c-a]` is `a`, `-` and `c`, and `[-a]` and `[a-]` are `-` and `a`. A format that ends before the `]` is an invalid specification. The null character can't be listed (it ends the format), and for `sscanf` it ends the input.

**`%c`.** If the input ends before the first character it is an input failure; if it ends after some, it is a matching failure, and the characters read before it have already been stored.

### The result and failures

- The functions return the number of input items **assigned** (conversions without `*`, other than `n`), which can be fewer than provided for, or even zero, after a matching failure.
- They return `EOF` if an input failure comes before the first conversion has been completed. A completed conversion with `*` counts as a conversion here: `sscanf("1", "%*d%d", &n)` returns 0, not `EOF`. Neither `%n` nor `%%` is a conversion for this rule.
- An input failure is the end of the input (or a read error) where a directive needs a character: before an ordinary character, at the start of a conversion after its white space, or before the first character of `%[` or `%c`. If the input ends in the middle of an item, the item ends there; when that is not a matching sequence (`-`, `+`, `1e`, `1e+`, `0x`, `infin`, `nan(ab`, one character for `%2c`) it is a **matching failure**, exactly as when the item is ended by its width (`%1d` of `-5`, `%2lf` of `1e5`) or by a character that cannot continue it (`-x`, `1ex`, `0xg`). Before any completed conversion, the function therefore returns 0, not `EOF`. A read error in the middle of an item is treated as the end of the input. After the input has ended, the functions read no more of it; `%n` still stores.
- This follows the normative text, not any implementation. C89 7.9.6.2 (and C99 7.19.6.2 in the same words): "If end-of-file is encountered during input, conversion is terminated. If end-of-file occurs before any characters matching the current directive have been read (other than leading white space, where permitted), execution of the current directive terminates with an input failure; otherwise, unless execution of the current directive is terminated with a matching failure, execution of the following directive (if any) is terminated with an input failure." Characters of the item have been read, so the end of file is not an input failure of this directive. C99 ¶10 then makes an input item that is not a matching sequence a matching failure. The one exception, C99 ¶9, is for an input item of length **zero**, which is an input failure when end-of-file or a read error prevented input; it does not apply once a character of the item has been read. ("Unless ... terminated with a matching failure" covers just this case: an item cut short by the end of file that is not a matching sequence.)
- **Invalid and unsupported specifications** (`%a`, `%F`, `%hhd`, `%lld`, `%zd`, `%ls`, `%l[`, an unknown specifier, a format that ends after the `%`, `*`, width or modifier) end the call as a matching failure would, before reading anything for them: the function returns the number of items assigned so far.
- `errno` is never cleared: it is only set, to `ERANGE`, by the conversions above, and by libc16's `fgetc` on a read error.
- **Streams.** `fscanf` reads with libc16's `fgetc` and pushes back with `ungetc`, so text-mode translation, the end-of-file and error flags, and `errno` on an error are libc16's. A null `fp` returns `EOF` without reading and leaves `errno` alone (C89 leaves it undefined). A stream not open for reading is an input failure, as libc16's `fgetc` reports one. After the call the stream continues with the first character not kept (the one pushed back, if any), so `fscanf(fp, "%d", &n)` on `12x` leaves `x` for the next `fgetc`.

### Choices beyond the C standard

Where C89 and C99 leave the behaviour undefined or to the implementation, this spec fixes one, and `tests/scan` checks it. A program that must also run with another C library must not rely on these rows:

| Case | C | Here | Other libraries |
|---|---|---|---|
| An integer out of range | undefined | as `strtol` or `strtoul` for a `long`, with `ERANGE`, then the low 16 bits without `l` | glibc does the same with its own type sizes |
| `-` with `o`, `u`, `x` | as `strtoul` | as `strtoul`: negated in `unsigned long` | |
| A range in a scanset (`a-z`) | implementation-defined | as above: inclusive, by `unsigned char` value; reversed or at either end, a literal `-` | glibc treats `[a-c-e]` the same way |
| `%5%`, `%*%`, `%l%` | undefined | invalid: the call ends | glibc accepts them as `%%` |
| A width of 0 (`%0d`) | the width must be greater than zero | as no width | |
| `h`, `l`, `L` on a conversion they do not apply to | undefined | ignored, except `l` with `c`, `s` and `[` (wide, C99): invalid | |
| `%*n` | undefined | stores nothing | |
| `%a`, `%F`, `hh`, `ll`, `j`, `z`, `t` | C99 | invalid: the call ends | a program must not use them |
| `%p` | implementation-defined: reads what `printf`'s `%p` writes | `OOOO` or `SSSS:OOOO`, as `printf` here writes it, 1 to 4 digits a part, either case | other libraries write and read `0x...` |
| An input failure after a suppressed conversion | `EOF` only before the first conversion | the suppressed conversion counts: the count is returned | glibc returns `EOF` when no item was assigned |
| `1e`, `0x`, `infinit`, `-` | not matching sequences (one character of pushback) | a matching failure; their characters are consumed | glibc agrees for `1e`, `0x` and `100ergs` |
| `%2c` with one character before the end of the input | not specified separately: the item is not a matching sequence (above) | a matching failure, as for every other item cut short; the character is stored | glibc returns `EOF` (an input failure) |
| A read error in the middle of an item | C99 ¶9 makes a read error an input failure for an empty item only | as the end of the input | |
| `inf`, `infinity`, `nan(...)` | C99 | accepted as `strtod` accepts them | |
| A `float` target | as `strtof` (C99) | rounded once, from the decimal | some libraries round through a `double` |
| A null `fp` | undefined | `EOF`, `errno` unchanged | |

## Memory and stack

- The engine keeps no static storage of its own and writes only through its pointer arguments and on the stack. The floating conversions use `k_dec`'s static big integers (shared with `strtod`), so a floating conversion is not reentrant, and must not run from an interrupt handler while `strtod` or another one is running.
- An input of any length (a number of 100,000 digits, a long run of white space) is read with the same bounded memory: digits beyond the 800th count only through whether one of them is non-zero, as in `strtod`.
- Stack: at most 320 bytes for `sscanf` and `vsscanf`, counting the call's arguments and return address; `fscanf` adds libc16's `fgetc`, `read` and DOS below it, at most 480 bytes in all. `tests/stack` measures them on the final library in every model (`docs/DESIGN.md` §8).

## Linking

- A program that calls `sscanf` links the engine, `sscanf` and `k_dec` (the exact decimal conversion, with its 672 bytes of static big integers), and from libc16 only `errno`. The floating conversion is part of the engine whatever conversions the program's formats use: the format is data, and there is no way to tell at link time that no floating conversion is used (`docs/DESIGN.md` §5, §8).
- `vsscanf` is the engine on a string on its own; `sscanf` does not link it. `vfscanf` is the stream function, and `fscanf`, `scanf` and `vscanf` are small members that call it. A program that calls `fscanf` links libc16's `fgetc` and `ungetc` and what they link; `scanf` and `vscanf` add `stdin`. A program that calls `sscanf` and none of these links none of that.
- No member links anything from Open Watcom's runtime or any `fpc` helper: integers are accumulated with shifts and adds, and floating values are built from their bits. The members use 8086 instructions only, and are built for the three memory models.

## Tests

`tests/scan` runs in every model. Each line of a data file has a format, an input, the expected return value, the number of characters the call reads and keeps, whether `errno` is `ERANGE`, and the bytes each target must receive. `tests/scan/gen` writes them from a model of this spec, with exact rational rounding for `float` and `double`, not from the host's C library. `scan` runs every line through `sscanf` and `vsscanf` with eight target buffers filled with two different patterns, so every byte written, and only those, is checked; `fscan` runs them through `fscanf` and `vfscanf` on a binary file, and also checks that the stream continues after the characters used. The corpus covers every integer conversion with every modifier, signs, prefixes, the limits of `int`, `long` and `unsigned long` and beyond, and widths that cut items; strings, characters and scansets (ranges, negation, `]` and `-` in every place, random sets); white space and ordinary characters, `%%`, `%n`, the end of the input in every place, the return value after suppressed conversions, and invalid specifications; and floating numbers: the syntax corpus of `tests/conv`, widths, long digit strings, random decimals to `float` and `double`, and the exact midpoints between neighbouring `float`s in every binade, with the values just above and below them. Items cut short by the end of the input, by the width and by a character that does not match are each checked first and after a completed conversion. Widths of 32767 and beyond (65535, 65536, 65537, 100000, 20 digits) are checked on short inputs in the corpus, and on an input of 33,000 characters through `sscanf` and `fscanf` (`widths.c`: each reads exactly 32767). `ptr.c` checks `%p` in each model: what `sprintf`'s `%p` writes reads back to the same pointer, either case, short parts, 5-digit parts, a missing or misplaced colon, `0x` and signs, widths that cut it, suppression, and a stream, with a full-length pointer at the very end of a file (the end is not met until the next read). Other programs read standard input through `scanf` and `vscanf`, check a null stream, a stream open for writing and one at its end, and check the members each function links (`tests/scan/members`).

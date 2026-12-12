# Spec: `difftime`

**Member:** `difftime`  
**Header:** `<kitchen16/time.h>`, which `<kitchen16.h>` includes  
**Tests:** `tests/time` (run by `tests/run-dos`)

This is the behavioural spec an implementation is written from (DESIGN.md, decision 6). It does not describe any existing implementation.

## Sources

C89 7.12.2.2; libc16's `<time.h>` (`time_t` is a `long`, seconds since 1970-01-01 00:00:00 UTC). libc16 has no `difftime` because it returns a `double`, and libc16 never references libkitchen16 (libc16's `docs/C90-COVERAGE.md` §8.4, rule 1).

## Interface

    double __cdecl difftime(time_t t1, time_t t0);

`__cdecl`; the result is returned as `docs/ABI.md` describes for a `double`.

## The header

`<kitchen16/time.h>` is libkitchen16's part of `<time.h>`, as `<kitchen16/stdio.h>` and `<kitchen16/stdlib.h>` are of theirs (issue #9). It declares `difftime`, and `time_t` with libc16's guard (`_LIBC16_TIME_T`), so it may be included alone, before or after libc16's `<time.h>`, and together with `<kitchen16.h>`, which includes it.

## Behaviour

- Returns `t1 - t0` in seconds, **exactly**, for every pair of `time_t` values. The difference needs up to 33 bits (`LONG_MAX - LONG_MIN` is `2^32 - 1`) and is computed without overflow; every such integer is a `double`.
- Equal times give `+0.0`.
- It does not use or change `errno`, and keeps no static storage other than the 8-byte result slot of every `double`-returning function (`docs/ABI.md`), so it is not reentrant from an interrupt handler.

## Linking

The member converts one `unsigned long` to a `double` and may negate it, so a program that calls it links those two `fpc` helpers (`__U4FD` and `__FDN`) and nothing else: about 250 bytes (`docs/DESIGN.md` §8). It links nothing from libc16 or Open Watcom's runtime, uses 8086 instructions only, and is built for the three memory models. A program that calls `difftime` must be compiled with `-fpc`, as any program that handles a `double`.

## Tests

`tests/time` runs in every model: `difftime` on pairs that reach every case (equal times, both orders, `LONG_MIN` and `LONG_MAX` in every combination, differences that need 32 and 33 bits and ones around `2^24`), compared bit for bit with the exact differences; and programs that include `<kitchen16/time.h>` alone, after `<time.h>`, and before `<time.h>` and `<kitchen16.h>`.

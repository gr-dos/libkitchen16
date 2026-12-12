# libkitchen16 — Design

**Project:** `gr-dos/libkitchen16`  
**Status:** Accepted design; see §7 for decisions  
**Target:** 16-bit real-mode DOS on Intel 8086/8088-compatible CPUs, Open Watcom C  
**License goal:** MIT, with independently implemented and auditable source

## 1. Purpose

libkitchen16 is the optional companion of [libc16](https://github.com/gr-dos/libc16) for what libc16 leaves out by its decision 3: floating point. It is what `perl16` (Perl 3, M3.3 of gr-dos/perl16#12) and Tcl16 need, and it was decided in perl16's `docs/M3-RUNTIME-AUDIT.md`, section 11. It provides:

| Module | Interface | Spec |
|---|---|---|
| `fpc` | the helpers `wcc -fpc` calls for `double` arithmetic, comparison and conversion | `docs/spec/fpc.md` |
| `fmt` | `vsnprintf`, `snprintf`, `vsprintf`, `sprintf`, with exact `%e %f %g` | `docs/spec/fmt.md` |
| `fmtio` | `vfprintf`, `fprintf`, `vprintf`, `printf` over libc16's `FILE` | `docs/spec/fmtio.md` |
| `scan` | `sscanf`, `fscanf`, `scanf` and their `v` forms, over a string or libc16's `FILE` | `docs/spec/scan.md` |
| `conv` | `strtod`, `atof`, correctly rounded | `docs/spec/conv.md` |
| `time` | `difftime` | `docs/spec/time.md` |
| `math` | C89 7.5 | `docs/spec/math.md` |

The overarching invariant is libc16's: **unused functionality must impose no code or data cost on a linked executable.** Every function is its own library member, and a program links only what it calls.

## 2. Boundaries

- libc16 never depends on libkitchen16, and links unchanged without it.
- libkitchen16 depends on libc16 for `errno`, for `FILE` output in `fmtio` and input in `scan`, for the headers (`<stdarg.h>`, `<stddef.h>`, `<stdio.h>`, `<errno.h>`) and the ABI, and for the startup of any program that uses it. `fpc` links nothing from libc16, and neither does any member that doesn't need `errno` or `FILE`. It is pinned by libc16 version (`scripts/fetch-libc16`).
- libkitchen16 ships its own `<math.h>`, and adds to `<stdio.h>`, `<stdlib.h>` and `<time.h>` through one part for each (issue #9): `<kitchen16/stdio.h>` (the `printf` and `scanf` families), `<kitchen16/stdlib.h>` (`strtod`, `atof`) and `<kitchen16/time.h>` (`difftime`), never in libc16's headers. `<kitchen16.h>` includes the three and declares nothing itself, so a program that includes it is as before. A part includes only what its declarations need: `<kitchen16/stdlib.h>` and `<kitchen16/time.h>` do not include `<stdio.h>`, so libc16's `<stdlib.h>` and `<time.h>` can include them, with `LIBC16_KITCHEN16` defined (gr-dos/libc16#62), without bringing in `<stdio.h>`. `tests/hdr` tests each header alone and together, and the opt-in, against stubs that do what #62 specifies until the pinned libc16 supports it.

## 3. Conventions followed from libc16

| | libc16 | here |
|---|---|---|
| Toolchain | Open Watcom `2026-10-01-Build`, JWasm v2.20 | the same pins and patches |
| Models | small, compact, large; one library each, from the same sources | `LIBK16.LIB`, `LIBK16C.LIB`, `LIBK16L.LIB` |
| Public functions | `__cdecl` | the same |
| Instructions | 8086 only (`scripts/check-8086`) | the same |
| Tests | DOSBox-X, `cputype=8086`, `tests/run-dos` | the same, with host-oracle corpora |
| Selective linking | an unused member changes nothing (`tests/check-selective`) | the same |
| Link maps | only the program's objects and the libraries (`scripts/check-map`) | the same, for libkitchen16's and libc16's |
| Provenance | a spec before code, clean-room sessions, an audit | the same (decision 6) |
| Versions and releases | `VERSION`, DOS style; a merged change tags `v<VERSION>` and publishes the ZIP and the source archive | the same (`.github/workflows`) |
| Protection of `main` | a pull request, the `ci` check, no force pushes | the same |

## 4. Floating point

Compiling with `-fpc` makes `wcc` call helpers for every `double` operation. libkitchen16 provides them (`docs/ABI.md`, "Floating-point helpers"), with IEEE 754 binary64 semantics: round to nearest even, subnormals, signed zeros, infinities and quiet NaNs; no exception flags, traps or `<fenv.h>`. There is no FPU build.

The formatter, `strtod` and the scanner do **not** use the helpers. They work on the bits of the `double` with integer arithmetic (a big integer of about 1,100 bits), so that they are exact and so that a program that formats or parses a number links no helper. The math functions are C compiled with `-fpc` and use the helpers.

## 5. Selective linking

A format engine and `strtod` are linked whole by the programs that use them. The floating-point conversions are part of the engine: libkitchen16 has no way to tell, at link time, that a program passes no `double`, because `wcc` leaves no marker for it (checked on our own objects). A program that needs only integers formats them with libc16's `libc16_ultoa` and `libc16_ltoa`, as libc16's decision 3 says. Each of the four string functions and four stream functions is its own member over the shared engine, so `sprintf` does not link `printf`'s stream code.

The scanf family is built the same way: one engine (`scan`), which reads through a callback, a member for each function, and `vfscanf` as the one stream member. The engine's floating conversions feed their digits to `k_dec`, the exact conversion `strtod` also uses, so the two share one copy of the big-integer code and its static storage. As for formatting, a program that reads only integers and strings links the floating conversion too (§8, "Size").

## 6. Verification

- **Oracles.** The host's C library (through Perl) is the oracle for `fmt`, `conv` and `math`, and the host's IEEE arithmetic for `fpc`. Corpora are generated by scripts in each suite and committed with the expected results; nothing is generated in CI.
- **Conformance bars.** `fpc`: bit-exact. `fmt`, `conv`: bit-exact and digit-exact. `math`: exact where the spec says, within 4 ulps otherwise (and exact powers for `pow`).
- **Coverage.** About 89,000 corpus lines, all run in every model:
  - `fmt` (34,500 lines) and `fmtio` (13,900) are generated by an exact big-integer model of the conversions, not the host's `printf`. They cover:
    - every flag combination, widths and precisions (with `*`);
    - `%d %i %u %o %x %X` with `h` and `l` (32-bit `long`);
    - `%e %f %g %E %G` at precisions from 0 to 1,100, with ties and other exact rounding cases, powers of ten, subnormals, the limits of the format, infinities and NaNs;
    - the integral fast path, and the 32,767-character limit.
  - `conv` (7,600) covers halfway cases, long digit strings, powers of two and ten, exponent limits and syntax.
  - `math` (9,900) covers each function's special values, `errno`, exact cases and random arguments.
  - `fpc` (16,600) checks every helper bit for bit, subnormals and NaNs included.
  - `scan` (7,500 lines, each through the string and the stream functions) is generated by a model of its spec with exact rounding to `float` and `double`; it covers every conversion and modifier, widths that cut items, the end of the input in every place, scansets, and the midpoints between neighbouring `float`s in every binade.
- **The emulator.** DOSBox-X with an 8086 core and no coprocessor (`fpu=false`) runs every program in every model. `tests/nofpu` probes for a coprocessor and fails if it finds one, so a library that needed an 8087 could not pass. `scripts/check-8086` rejects any instruction an 8086 lacks, x87 ones included, in the members and the test programs (all but the probe itself).
- **Call sites.** `tests/check-abi` compiles fixtures and checks the helper symbols and calls, as libc16 does for its helpers.
- **Similarity audit.** `make audit` compares each member's code with Open Watcom's DOS C library, its software and 8087 math libraries and its emulator, and prints only scores. A member with at least 16 runs and a best score over 0.50 fails.

## 7. Decisions

1. **Open Watcom and JWasm pins** are libc16's. Change them only together with libc16 and GR-DOS.
2. **libc16 is a pinned dependency**, fetched from a release by version and SHA-256 (`scripts/fetch-libc16`), or taken from `LIBC16_ROOT`. Moving the pin is a deliberate change of its own.
3. **Calling convention.** Public functions are `__cdecl`. `double` arguments and results follow `docs/ABI.md`. The helpers keep the conventions Open Watcom mandates for `-fpc`, found by experiments on our own objects.
4. **Floating-point model.** IEEE 754 binary64, no flags. `__FDC` reports a NaN as "greater": the compiler branches on signed conditions that make `<` and `>=` complements, so at least two of the four relational operators are wrong for a NaN whatever the helper does, and "greater" is the least damaging choice (`docs/spec/fpc.md`, "Comparison"). The compiler also tests only the high 16 bits for comparisons with a literal `0.0`, `!x` and `if (x)`; the spec gives tested idioms for programs that need IEEE results. `double` to integer conversions are defined for every value (`docs/spec/fpc.md`).
5. **Formatting.** `%e %f %g` are exactly rounded at any precision, from the exact binary value; `%p` is `OOOO` with near data and `SSSS:OOOO` with far, and the scanf family reads it back; no `%a`, C99 length modifiers or wide characters. `int` is 16 bits, so a result longer than 32767 characters is an error (`ERANGE`).
6. **Provenance.** Each module has a behavioural spec before it is implemented. The helpers, the formatting and conversion code and the math functions are written by separate sessions that are given only the spec, the tests, the headers and the build, and read no Open Watcom runtime source, header or library disassembly. The host's C library is a test oracle, never a source. `docs/LICENSE-PROVENANCE.md` records each module. Before the first release an automated similarity audit reports only scores.
7. **Models.** The same three as libc16, from the same sources; an assembly member uses `src/model.inc`. The tiny, medium and huge models are not supported.
8. **Releases.** `VERSION` is DOS style. Merging a pull request that changes it tags and publishes it, as libc16 does.
9. **Delivery.** Small, focused commits.
10. **Stack and size.** Each module's spec states a stack bound. Measured figures are in §8.

## 8. Measurements

### Stack

Measured by `tests/stack` on the final library, in each model, with the real `fpc` helpers linked: the stack below the call's stack pointer is filled with a pattern, one call is made with interrupts off, and the lowest byte changed is the high-water mark. The figure includes the call's arguments, its return address and every function below it, the helpers too. The inputs are every value of a set (zeros, subnormals, the limits of the format, 1e22 and 1e300 for the argument reduction, the edges of overflow and underflow, infinities, a NaN) for each function of one argument, every pair of a smaller set for those of two, hard cases of `pow` and `ldexp`, and long, halfway and out-of-range strings for `strtod`, so the error branches and the nested helper calls are in it. `make test` runs it (`tests/stack/cases`; the output of `-v`, in `build/MODEL/tests/stack/*.OUT`, is the table) and fails if a function is over the bound of its spec.

| Function | Small | Compact | Large | Bound (spec) |
|---|---|---|---|---|
| `fpc` helper, the deepest (`__FDM`) | 44 | 48 | 54 | 64 |
| `strtod` (with `k_dec`) | 90 | 102 | 106 | 160 |
| `atof` (one more call) | 100 | 116 | 122 | 160 |
| `snprintf`, the widest format | 498 | 526 | 534 | 900 |
| `fprintf` to a file, all of libc16's `fwrite` and DOS below it | 810 | 850 | 866 | `fmt`'s plus 160 plus libc16's |
| `sscanf`, the deepest conversion | 174 | 218 | 232 | 320 |
| `fscanf` from a file, libc16's `fgetc`, `read` and DOS below it | 230 | 274 | 294 | 480 |
| `pow`, the deepest of `math` | 380 | 384 | 396 | 448 |
| `log10` | 364 | 370 | 380 | 448 |
| `sin`, `cos`, `tan` (1e22) | 340 | 352 | 362 | 448 |
| `log` | 342 | 348 | 358 | 448 |
| `atan2` | 300 | 302 | 312 | 448 |
| `sqrt` | 114 | 116 | 120 | 448 |
| `fmod` | 94 | 92 | 94 | 448 |
| `fabs` | 12 | 16 | 18 | 448 |

The helper figures have the measuring function's own 18 bytes taken off. The other `math` functions are between these (`tests/stack` prints each). `fprintf` is measured with interrupts on once DOS has turned them on, so it can include a few tens of bytes of a timer interrupt; every other figure is exact. The `math` bound was 400 before it was measured: `pow` is 396 in the large model, so the bound is 448 (about 50 bytes for a change in code generation), and a program must allow the measured figure.

`strtod`'s figures grew by 16 to 24 bytes when its digits moved to `k_dec` (one more call) for the scanf family. `strtod`, the floating conversions of `scanf` and the `math` functions keep static data (`k_dec`'s two big integers, 672 bytes, and an 8-byte result slot for every `double`-returning function), so they are not reentrant.

### Size

Measured by `make size` (`tests/size`): `tests/size/size.c` is linked once per profile, like any consumer, and `tests/size/report` gives what each adds to a program that calls nothing of libkitchen16's (`base`). That is libkitchen16's members and what of libc16 they bring in (`errno`, and for `fprintf` and `printf` the `FILE` output down to `write`). Each cell is image / memory / DGROUP, in bytes:

- **image:** the executable's load image (code and initialised data);
- **memory:** what DOS must give the program to load it, the image plus the minimum allocation;
- **DGROUP:** the near data, which is at most 64 KB.

| Profile | Small | Compact | Large |
|---|---:|---:|---:|
| one addition (`__FDA`) | 960 / 960 / 0 | 1008 / 1008 / 0 | 1024 / 1024 / 0 |
| every `fpc` helper | 2448 / 2448 / 0 | 2576 / 2576 / 0 | 2640 / 2640 / 0 |
| `snprintf("%g")` | 5038 / 5038 / 64 | 5630 / 5630 / 64 | 5646 / 5646 / 64 |
| `sprintf("%.20g")` | 5024 / 5024 / 64 | 5616 / 5632 / 80 | 5648 / 5664 / 80 |
| `printf("%g")` (with libc16's `FILE` output) | 5582 / 5630 / 144 | 6258 / 6306 / 144 | 6290 / 6338 / 144 |
| `printf("%d %s")`, integers and strings only | 5570 / 5618 / 144 | 6262 / 6294 / 144 | 6294 / 6326 / 144 |
| `strtod` | 2652 / 3356 / 720 | 2940 / 3644 / 720 | 2956 / 3660 / 720 |
| `sscanf("%d %s %c %[a-z]")`, integers and strings only | 4956 / 5676 / 752 | 5516 / 6236 / 752 | 5564 / 6284 / 752 |
| `sscanf("%lf %e")` | 4964 / 5668 / 720 | 5540 / 6260 / 736 | 5588 / 6308 / 736 |
| `fscanf("%d")` (with libc16's `FILE` input) | 5456 / 6320 / 912 | 6100 / 6964 / 912 | 6164 / 7028 / 912 |
| `difftime` | 232 / 232 / 16 | 248 / 248 / 16 | 264 / 264 / 16 |
| `sqrt` | 1432 / 1432 / 16 | 1592 / 1592 / 16 | 1592 / 1592 / 16 |
| `sin` | 6872 / 6872 / 416 | 7160 / 7160 / 416 | 7384 / 7384 / 416 |
| `exp` | 4960 / 4960 / 192 | 5168 / 5184 / 208 | 5344 / 5360 / 208 |
| `log` | 4608 / 4608 / 144 | 4768 / 4784 / 160 | 4976 / 4992 / 160 |
| `pow` | 11480 / 11480 / 432 | 11912 / 11912 / 432 | 12344 / 12344 / 432 |
| `atan2` | 5248 / 5248 / 288 | 5376 / 5376 / 288 | 5600 / 5600 / 288 |
| what perl16 uses: the helpers, `sprintf`, `vsprintf`, `fprintf`, `atof`, `atan2 cos exp log modf pow sin sqrt` | 28932 / 29684 / 2016 | 30744 / 31480 / 2016 | 31544 / 32280 / 2016 |
| every function | 43134 / 44046 / 2704 | 46166 / 47078 / 2720 | 47382 / 48294 / 2720 |

The `fpc` helpers share one core member (`fdcore`), so the first operation costs about 1 KB and all of them about 2.5 KB. `pow` is the largest single function: it brings in most of the `k_*` kernels, which `exp`, `log`, `sin` and `atan2` share, so a second function costs much less than its own row. The `perl` row is perl16's set, about 31 KB in the large model. `strtod`'s 672 bytes of big integers are uninitialised data in DGROUP. The libraries themselves are 82,944 (`LIBK16.LIB`), 86,528 and 88,576 bytes.

What a program pays for formatted input and output whatever its formats use (libc16's `docs/C90-COVERAGE.md` §7.2, issue #7):

- **An integer-only `printf`** links everything `printf("%g")` does, the floating conversions included: 5,570 bytes against 5,582 in the small model (the 12 bytes are the format strings). It links no `fpc` helper and no `fdcore` (`tests/fmt/members`, `tests/fmtio/members`), since the formatter works on the bits of a `double`. The floating part is inside the single engine member `fmt`, which the integer conversions are in too.
- **An integer-only `sscanf`** (`%d %s %c %[`) links the same as one with `%lf %e`: 4,956 bytes and 752 of DGROUP against 4,964 and 720 (the differences are the program's own data). That is the engine (about 2 KB) and `k_dec` (about 2.3 KB, and its 672 bytes of big integers in DGROUP), and no `fpc` helper. `strtod` itself is not linked; `k_dec` is the part of it the scanner needs.
- Neither engine can leave its floating conversions out: the format is data, and `wcc` leaves no mark in an object that a call passes or reads a `double` (§5). Making them separable would need a second entry point that a program opts in to; a program that must be smaller uses libc16's `libc16_ltoa` and `libc16_ultoa`, or reads integers with `strtol`.
- Moving `strtod`'s digits to `k_dec`, so that the two share them, cost `strtod` 288 bytes in the small model (2,364 to 2,652; also 16 of DGROUP), for one more call and the rounding to a `float`; a program that uses both `strtod` and `sscanf` pays for the big-integer code once.

### Speed

Measured by `make bench` (`tests/bench/bench.c`), under DOSBox-X with an 8086 core, no coprocessor, and a fixed 315 cycles per millisecond, about an IBM PC's 4.77 MHz 8088. perl16's `scripts/bench` uses the same setting. DOSBox-X counts instructions, not 8088 clock cycles, so the figures are good for comparing functions, models and versions, not as an exact prediction for real hardware.

Each operation is repeated for at least 2 seconds of BIOS timer ticks, and the loop's own cost (`none`) is taken off. A figure is good to about 3%. Times are for one call, in microseconds; the last column is the number of calls timed in the small model.

| Group | Operation | s (µs) | c (µs) | l (µs) | Calls timed |
|---|---|---:|---:|---:|---:|
| fpc | `none` | 69.6 | 79.5 | 79.5 | 28412 |
| fpc | `__FDA a+b` | 1,080 | 1,078 | 1,109 | 1720 |
| fpc | `__FDS a-b` | 1,127 | 1,129 | 1,159 | 1652 |
| fpc | `__FDM a*b` | 1,916 | 1,914 | 1,955 | 996 |
| fpc | `__FDD a/b` | 4,874 | 4,864 | 4,914 | 400 |
| fpc | `__FDC a<b` | 152 | 152 | 159 | 8908 |
| fpc | `__FDN -a` | 9.9 | 10.0 | 13.3 | 24860 |
| fpc | `__FDI4 (long)a` | 599 | 589 | 593 | 2956 |
| fpc | `__FDU4 (unsigned long)a` | 388 | 378 | 384 | 4324 |
| fpc | `__I4FD (double)long` | 411 | 398 | 401 | 4116 |
| fpc | `__U4FD (double)unsigned long` | 292 | 282 | 288 | 5476 |
| fpc | `__FDFS (float)a` | 232 | 222 | 225 | 6556 |
| fpc | `__FSFD (double)float` | 113 | 103 | 109 | 10848 |
| fmt | `snprintf %d` | 2,098 | 2,405 | 2,430 | 912 |
| fmt | `snprintf %.20g 42` | 12,289 | 12,929 | 12,929 | 160 |
| fmt | `snprintf %g` | 15,876 | 16,398 | 16,398 | 124 |
| fmt | `snprintf %.20g` | 24,647 | 26,660 | 26,660 | 80 |
| fmt | `snprintf %.20g 0.1` | 24,124 | 25,938 | 25,938 | 84 |
| fmt | `snprintf %e` | 16,866 | 17,575 | 17,575 | 120 |
| fmt | `snprintf %.2f` | 16,408 | 17,575 | 17,575 | 120 |
| fmt | `snprintf %.17g DBL_MAX` | 384,408 | 384,398 | 384,398 | 8 |
| fmt | `snprintf %.17g DBL_TRUE_MIN` | 398,140 | 404,995 | 404,995 | 8 |
| conv | `strtod 12345` | 19,471 | 19,694 | 19,694 | 104 |
| conv | `strtod 3.14159` | 34,716 | 35,230 | 35,230 | 60 |
| conv | `strtod 17 digits` | 50,736 | 50,726 | 50,726 | 40 |
| conv | `strtod DBL_MAX` | 837,543 | 837,533 | 837,533 | 4 |
| conv | `strtod 2^53+1 (halfway)` | 28,156 | 28,146 | 28,146 | 72 |
| conv | `atof 3.14159` | 35,240 | 35,230 | 35,230 | 56 |
| math | `sqrt` | 192,169 | 196,736 | 196,736 | 12 |
| math | `floor` | 848 | 811 | 814 | 2156 |
| math | `fmod` | 44,869 | 46,108 | 46,108 | 44 |
| math | `modf` | 1,940 | 1,906 | 1,906 | 984 |
| math | `sin` | 70,549 | 70,539 | 72,500 | 28 |
| math | `cos` | 72,510 | 72,500 | 74,462 | 28 |
| math | `tan` | 157,841 | 157,831 | 161,264 | 16 |
| math | `atan` | 41,124 | 41,115 | 42,259 | 48 |
| math | `atan2` | 123,513 | 123,503 | 126,936 | 16 |
| math | `exp` | 123,513 | 123,503 | 126,936 | 16 |
| math | `log` | 228,786 | 228,776 | 233,354 | 12 |
| math | `log10` | 253,960 | 253,950 | 260,816 | 8 |
| math | `pow x^10` | 192,169 | 192,159 | 196,736 | 12 |
| math | `pow x^y` | 391,274 | 391,264 | 398,130 | 8 |
| math | `sinh` | 39,012 | 39,002 | 40,058 | 52 |
| math | `asin` | 384,408 | 391,264 | 398,130 | 8 |

Some things stand out:

- **Arithmetic.** An addition takes about 1.1 ms and a division about 4.9 ms. A comparison or a conversion is a few hundred µs.
- **Formatting.** `%.20g` of a non-integral value, which Perl 3 uses for every number it prints, takes about 25 ms. The integral fast path takes 12 ms. Exact conversion of the extreme values takes most of 0.4 s (`%.17g` of `DBL_MAX` or of the smallest subnormal).
- **`strtod`.** A short decimal takes 20–35 ms, 17 digits 50 ms, and `DBL_MAX`, whose exact conversion uses the widest big integers, 0.84 s.
- **`math`.** Each function takes tens to hundreds of milliseconds. `log`, `log10`, `asin` and `pow` with a non-integer exponent take 0.2–0.4 s, and `sqrt` 0.19 s.

These are the first figures. Nothing has been tuned for speed yet.

### Memory

A program needs the stack figures above, and the DGROUP column of the size table. That column is all of libkitchen16's static data: `strtod`'s two big integers (672 bytes), an 8-byte result slot for every `double`-returning function, and constant tables. Nothing in libkitchen16 uses the heap.

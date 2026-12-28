# Clang trunk checks the size you pass to read()

LLVM commit [f3b0e533](https://github.com/llvm/llvm-project/commit/f3b0e533f77747e0ee5b78004ab886596ca4a14f)
(2026-12-23) adds nine `<unistd.h>` functions to `-Wfortify-source`, which is on by default. These
files show what Clang trunk, Clang 23.1.8 and GCC 16.2 report, and what none of them reports.

## Files

| file | role |
|---|---|
| `examples/nine_calls.cpp` | nine calls with a wrong constant size; compile it and read the warnings |
| `examples/missed_by_clang.cpp` | six overflows Clang trunk does not report |
| `examples/size_from_buffer.cpp` | the size taken from a span; with an argument, a run-time count that overflows |

Nothing calls the functions with the constant sizes, so every default build exits 0.

## Observed, 2026-12-28, Compiler Explorer, x86-64 Linux

Compilers: `clang_trunk` (clang 24.0.0git, b2a02fa0943d, build of 2026-12-28), `clang2318`
(Clang 23.1.8), `g162` (GCC 16.2). Each file at `-std=c++23 -O0` and `-std=c++23 -O2`, no warning flags.

`nine_calls.cpp`, warnings per compiler:

| function | Clang 23.1.8 | Clang trunk | GCC 16.2 |
|---|---|---|---|
| `read`, `pread`, `pread64` | none | `-Wfortify-source` | `-Wstringop-overflow=` |
| `readlink`, `readlinkat` | none | `-Wfortify-source` | `-Wstringop-overflow=` |
| `getcwd` | none | `-Wfortify-source` | none (also none with `-Wall -Wextra`) |
| `write`, `pwrite`, `pwrite64` | none | `-Wfortify-source` | `-Wstringop-overread` |

`missed_by_clang.cpp`: Clang trunk and 23.1.8 report nothing. GCC 16.2 reports:

| options | warnings |
|---|---|
| `-O0` | 2 (pointer alias, struct member) |
| `-O2` | 4 (GCC folds identical functions, so the span and parameter cases are not repeated) |
| `-O2 -fno-ipa-icf` | 6 |

`size_from_buffer.cpp`: no compiler warns, at either level.

| build | argument | result |
|---|---|---|
| any of the above, `g162` and `clang_trunk` | none | `got 10 bytes into a 10-byte buffer`, exit 0 |
| `-O1 -g -fsanitize=address` | `20` | `stack-buffer-overflow`, `WRITE of size 20`, exit 1 |
| `-O1` | `20` | `got 20 bytes into a 10-byte buffer`, exit 0 (undefined behaviour) |

A separate probe, not an example file, passed `-O2 -D_FORTIFY_SOURCE=3` with the same run-time count:
both `g162` and `clang_trunk` aborted with `buffer overflow detected`.

## Live

- Nine calls on Clang trunk: https://godbolt.org/z/jMdPPnW1E
- Missed by Clang, on GCC 16.2: https://godbolt.org/z/YTnxbzrnr
- Run-time count under AddressSanitizer, argument 20: https://godbolt.org/z/M3qoedbWW

The `-Wfortify-source` entry is in the in-progress release notes on LLVM main, numbered 24.0.0 on
2026-12-28. No release contains it yet.

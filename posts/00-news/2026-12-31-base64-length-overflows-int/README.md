# A buffer length computed in int

The padded base64 length with its terminating NUL is `4 * ((len + 2) / 3) + 1`.
In `int` it overflows from `len == 1610612734`. `examples/encoded_length.cpp`
shows the two failing lengths and a checked `std::size_t` version. It computes
lengths only: nothing is encoded and nothing large is allocated.

The occasion is CVE-2026-121481 in the
[OpenSSL advisory of 22 December 2026](https://openssl-library.org/news/secadv/20261222.txt).
The code here is not OpenSSL code.

[Run it on Compiler Explorer](https://godbolt.org/z/G84394Yd6) (GCC 16.2,
`-std=c++26 -O2 -Wall -Wextra -fsanitize=signed-integer-overflow`).

## Observed output

Compiler Explorer, x86-64, 30 December 2026. Exit code 0.

```text
len 1610612734
  int     -2147483647
  size_t  2147483649
len 2147483647
  int     1431655769
  size_t  2863311533
```

With `-fsanitize=signed-integer-overflow`, GCC 16.2 and GCC trunk also print:

```text
/app/example.cpp:29:27: runtime error: signed integer overflow: 536870912 * 4 cannot be represented in type 'int'
/app/example.cpp:29:35: runtime error: signed integer overflow: 2147483647 + 2 cannot be represented in type 'int'
```

The `int` values are undefined behaviour. These are what these builds produced.

## Warnings

A cut-down file with only the `int` formula and a `volatile` length gave no
overflow warning:

| compiler | options |
|---|---|
| GCC 16.2 (`g162`) | `-std=c++26 -Wall -Wextra -Wconversion -Wsign-conversion -Wpedantic -Wstrict-overflow=5 -fanalyzer -O2` |
| GCC trunk (`gsnapshot`) | `-std=c++26 -Wall -Wextra -Wconversion -Wsign-conversion -Wpedantic -O2` |
| Clang 22.1 (`clang2210`) | `-std=c++26 -Weverything` without the C++98 groups, `-O2` (one `-Wmissing-prototypes` note) |
| MSVC (`vcpp_v19_latest_x64`) | `/std:c++latest /W4 /O2` |

With `-fsanitize-trap` added, the GCC 16.2 build ends in SIGILL with no message.

## Compiler support

- The example needs `std::saturating_mul` and `std::saturating_add`. Clang 22.1
  with libc++ does not declare them.
- `ckd_mul` from `<stdckdint.h>` is not `constexpr` in GCC 16.2, so the example
  uses the saturating functions in order to `static_assert` the results.

# GCC trunk warns when a marked length is stored in an int

The `no_implicit_truncation` type attribute, added to GCC's development branch by
[commit 5f20995b204c](https://github.com/gcc-mirror/gcc/commit/5f20995b204ce1a9794dbdb9269e27df4ff1a6c6)
(1 December 2026, [PR 96570](https://gcc.gnu.org/PR96570)). GCC 17 is not released.

| File | What it shows |
|---|---|
| `examples/truncated_length.cpp` | a length above `INT_MAX` reported as 16, through four narrowing shapes and a checked one |
| `examples/field_shape.c` | a plain and a marked `long` field assigned through an `int*`, in C |

## Runs, Compiler Explorer, 2026-12-24

Trunk was `17.0.0 20261223 (experimental)`.

`truncated_length.cpp` builds and exits 0 everywhere below. Narrowing warnings per function:

| Compiler and options | plain field | marked field | through `auto` | through template |
|---|---|---|---|---|
| GCC trunk, `-std=c++26` (with or without `-Wall -Wextra`) | quiet | warns | quiet | quiet |
| GCC 16.2, `-std=c++26 -Wall -Wextra` | quiet | quiet | quiet | quiet |
| GCC 16.2, `-std=c++26 -Wconversion` | warns | warns | warns | warns |
| Clang 22.1, `-std=c++26 -Wshorten-64-to-32` | warns | warns | warns | warns |

Program output, the same in all four:

```
cached length:     4294967312
plain long field:  16
marked field:      16
through auto:      16
through template:  16
checked:           refused
```

GCC 16.2 also prints `'gnu::no_implicit_truncation' scoped attribute directive ignored [-Wattributes]`,
and Clang 22.1 prints an unknown-attribute warning.

`field_shape.c`: GCC trunk `-Wall -Wextra` warns on `restore_marked` only. GCC 16.2 `-Wall -Wextra`
warns about the ignored attribute only; `-Wconversion` warns on both assignments.

## Further runs, not in the files

Same date and compilers.

| Code | Result |
|---|---|
| `void widen(cached_len& t, int i) { t = i; }` | trunk: `conversion to ... from narrower integer type`; GCC 16.2 `-Wconversion`: quiet |
| `*len = static_cast<int>(enc.len);` | quiet on trunk and GCC 16.2, with and without `-Wconversion` |
| `*len = enc.len + 1;` with a marked field | trunk warns |
| `int f(std::time_t t) { return t; }` | trunk `-Wall -Wextra`: quiet |
| `-Werror=conversion-attribute` on trunk | the warnings become errors |
| `-Wshorten-64-to-32` on GCC 16.2 | `unrecognized command-line option` |
| `int x{v};` with `const long& v` | GCC 16.2 and trunk warn with `-Wnarrowing`, no flags needed |

A header that must build on older compilers with `-Werror` (run on GCC 16.2 and Clang 22.1 with
`-Wall -Wextra -Werror`, and on trunk, where it warns):

```cpp
#if __has_attribute(no_implicit_truncation)
using len_t [[gnu::no_implicit_truncation]] = long;
#else
using len_t = long;
#endif
```

## Compiler Explorer links

- GCC trunk, `-std=c++26`: https://godbolt.org/z/bscK17ss1 (trunk moves, so output can change)
- GCC 16.2, `-std=c++26 -Wconversion`: https://godbolt.org/z/o3bTqEMGj

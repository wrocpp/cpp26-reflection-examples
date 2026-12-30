# A new GCC flag treats unextended classes as final

GCC trunk has `-fcomplete-class-hierarchy`
([commit 45922c0122](https://github.com/gcc-mirror/gcc/commit/45922c0122), Martin Jambor,
2026-12-18). With `-flto` or `-fwhole-program`, devirtualization assumes a class with no visible
descendants is final. Here a shared library derives from the class, so the assumption is false and the
program runs the base function without any diagnostic.

## Files

| file | role |
|---|---|
| `examples/handler.hpp` | `Handler`, one virtual function |
| `examples/library.cpp` | `UrgentHandler`, built into a shared library |
| `examples/main.cpp` | asks a local `Handler` and the library's object |
| `examples/CMakeLists.txt` | `checked` (without the flag) and `assumed` (with it) |
| `examples/one_file.cpp` | `ask()` alone, for the assembly; also used for `final` and the warning |

```sh
cmake -S examples -B build
cmake --build build
./build/checked   # local 1, from the library 9   (exit 0)
./build/assumed   # local 1, from the library 1   (exit 0, wrong)
```

It needs GCC trunk; `g162` rejects the option as unrecognized.

## Observed, 2026-12-30, Compiler Explorer

`gsnapshot`, x86-64 GCC 17.0.0 20261230 (experimental). The output lines above are the observed ones.

- `checked`, live: https://godbolt.org/z/fqqsddaP3
- `assumed`, live: https://godbolt.org/z/TK5o38s53
- One-file assembly, without and with the flag: https://godbolt.org/z/nsEzWsdhx

### Other library shapes

Each row is the same three sources with the lines after `set(CMAKE_CXX_STANDARD_REQUIRED ON)`
replaced by the block below. `<kind>` is `SHARED` or `STATIC`, `<mode>` is `-fwhole-program` or
`-flto`, and `<flag>` is empty or `-fcomplete-class-hierarchy`. With `-fwhole-program`, the
`target_link_options` line is left out.

```cmake
add_library(library <kind> library.cpp)
target_compile_options(library PRIVATE -O2)
add_executable(app main.cpp)
target_compile_options(app PRIVATE -O2 <mode> <flag>)
target_link_options(app PRIVATE -flto <flag>)
target_link_libraries(app PRIVATE library)
```

For the archive built with LTO, the library options are `-O2 -flto` and these lines come first:

```cmake
set(CMAKE_AR gcc-ar)
set(CMAKE_RANLIB gcc-ranlib)
set(CMAKE_CXX_COMPILER_AR gcc-ar)
set(CMAKE_CXX_COMPILER_RANLIB gcc-ranlib)
```

The numbers are the library object's answer.

| library | program options | without the flag | with the flag |
|---|---|---|---|
| `SHARED` | `-O2 -fwhole-program` | 9 | 1 |
| `SHARED` | `-O2 -flto` | 9 | 1 |
| `STATIC` | `-O2 -fwhole-program` | 9 | 1 |
| `STATIC` | `-O2 -flto` | 9 | 1 |
| `STATIC`, built with `-O2 -flto` | `-O2 -flto` | 9 | 9 |

With the `local` object removed from `main.cpp` and the flag on, the `-flto` rows for both libraries
without LTO print 9. The two `-fwhole-program` rows still print 1.

### final

`one_file.cpp` with `struct Handler final` and an appended `UrgentHandler : Handler`, on `g162`:

```text
error: cannot derive from 'final' base 'Handler' in derived type 'UrgentHandler'
```

`one_file.cpp` as committed, on `gsnapshot` with
`-std=c++23 -O2 -fwhole-program -Wsuggest-final-types`:

```text
warning: Declaring type 'struct Handler' final would enable devirtualization of 1 call [-Wsuggest-final-types]
```

## Not run

`dlopen`, a shared library built with LTO, other targets than x86-64, and Clang.

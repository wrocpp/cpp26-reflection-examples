# A structured binding pack crashes GCC under -flto

Companion to the wro.cpp short "A C++26 structured binding pack crashes GCC's LTO writer". A structured binding pack
(`const auto& [... member] = values;`) in a function template stops GCC 16.1, 16.2 and trunk with an internal compiler error
when it writes an LTO object. The bug is [GCC bug 123970](https://gcc.gnu.org/bugzilla/show_bug.cgi?id=123970). The examples
contain no macros, and every default build below exits 0.

- `examples/pack_crash.cpp`: the pack. It builds and runs without `-flto`; with `-flto` the compiler crashes. Compiler Explorer
  (g162, `-std=c++26 -O2 -flto`, compile only, shows the crash): https://godbolt.org/z/bsY4zs46a
- `examples/pack_rewrite.cpp`: the same call for a tuple-like type, through an index sequence and through `std::apply`, plus a
  pack in a `consteval` function. Compiler Explorer (g162, `-std=c++26 -O2 -flto`): https://godbolt.org/z/EePaYqxKv
- `examples/reflection_rewrite.cpp`: the same call for a plain aggregate, through reflection and an index sequence.
  Compiler Explorer (g162, `-std=c++26 -freflection -O2 -flto`): https://godbolt.org/z/vKrTche4a

All results were taken on Compiler Explorer on 2026-11-28. Trunk was `gcc version 17.0.0 20261128 (experimental)`, commit
f448da76874.

## pack_crash.cpp

Default build: `g++ -std=c++26 -O2 pack_crash.cpp`. It prints `area: 76800` and exits 0 on g162 and gsnapshot.

| compiler | options | result |
|---|---|---|
| g161, g162, gsnapshot | `-std=c++26 -O2 -flto` | internal compiler error, quoted below |
| armug1620 (ARM GCC 16.2.0, arm-unknown-eabi) | `-std=c++26 -O2 -flto -c` | the same internal compiler error |
| g162 | `-std=c++26 -O2` | builds, prints `area: 76800`, exits 0 |
| g162 | `-std=c++26 -O2 -flto -fno-lto` | builds, prints `area: 76800`, exits 0 |

The message, the same on all four compilers with `-c`:

```text
during IPA pass: modref
<source>:38:1: internal compiler error: tree code 'decltype_type' is not supported in LTO streams
   38 | }
      | ^
```

Line 38 is the last line of the file, the closing brace of `main`. The location does not point at the pack.

The three lines of comment 8 on the bug crash in the same way on g161, g162, gsnapshot and armug1620 with
`-std=c++26 -flto -c`, at `3:19`:

```cpp
struct S {};
template <class T> void f(T t) { auto [...x] = t; }
template void f(S);
```

With a `main` added, g151 rejects the syntax (`expected identifier before '...' token`) and clang2210 (clang 22.1.0) builds it
with `-std=c++26 -flto` (and compiles it with `-flto -c`).

A `static constexpr auto [a, ...r] = std::array{1, 2, 3};` in an ordinary function template (scratch file) also crashes g162
with `-std=c++26 -flto`. Only a pack in a `consteval` function avoided the crash.

## pack_rewrite.cpp

```text
area: 76800
area: 76800
```

Builds and exits 0 on g161, g162 and gsnapshot with `-std=c++26 -O2 -flto`, and on g162 without `-flto`. The `static_assert` on
`sum_of_elements` evaluates a structured binding pack in a `consteval` function; that pack does not reach the LTO writer.

## reflection_rewrite.cpp

```text
area: 76800
```

Builds and exits 0 on g161, g162 and gsnapshot with `-std=c++26 -freflection -O2 -flto`, and on g162 without `-flto`. A `template for`
loop over the members also builds with `-flto` on g162 and gsnapshot (checked on a scratch file), but it visits one member at a
time, and a single call with all members needs a pack.

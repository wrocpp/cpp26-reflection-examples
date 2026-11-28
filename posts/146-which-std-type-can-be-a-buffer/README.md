# Which standard type can be a pimpl's buffer?

Companion to episode 2 of the wro.cpp series "Pimpl and type erasure in C++26". The candidates are
`std::inplace_vector<std::byte, N>`, the deprecated `std::aligned_storage`, and a union, which C++26 makes easier to use
with trivial unions (P3074R7). For a pimpl, whose header sees `Impl` only declared, the answer is still an aligned byte
array. The examples contain no macros.

- `examples/buffer_candidates.cpp`: size and alignment of an `inplace_vector` of bytes and of an aligned byte array,
  against an `Impl` of 72 bytes aligned to 8. Compiler Explorer (g162, `-std=c++26 -O1`): https://godbolt.org/z/bchGKTYMf
- `examples/union_slot_today.cpp`: a slot for a known type built from a union with a hand-written constructor and
  destructor, usable in constant evaluation. Compiler Explorer (g162, `-std=c++26 -O1`): https://godbolt.org/z/xa81rzsEd
- `examples/union_slot_trivial.cpp`: the same slot without the hand-written members, which needs trivial unions.
  Compiler Explorer (gsnapshot, `-std=c++26 -O1`): https://godbolt.org/z/76oqKz6aj. The link runs GCC trunk, so its
  result can change as trunk moves.

All Compiler Explorer runs are from 2026-11-28. Every default build exits 0.

## buffer_candidates.cpp

On g162 and gsnapshot:

```text
std::inplace_vector<std::byte, 72>         sizeof 73  alignof 1  can hold Impl: no
alignas(Impl) std::array<std::byte, 72>    sizeof 72  alignof 8  can hold Impl: yes
```

libstdc++ 16.2's `<inplace_vector>` keeps the elements in a union and the count in `_M_size`, whose type is the smallest
unsigned type that can hold N (here `unsigned char`). So the vector is 72 bytes plus a one-byte count, with the alignment
of `std::byte`. The standard fixes neither number. clang_trunk with `-stdlib=libc++` has no `<inplace_vector>`: `fatal error:
'inplace_vector' file not found`.

`std::aligned_storage_t<72, 8>` still compiles, and g162 warns by default (C++23 deprecated it, P1413 "Deprecate std::aligned_storage and std::aligned_union"):

```text
warning: 'using std::aligned_storage_t = struct std::aligned_storage<72, 8>::type' is deprecated [-Wdeprecated-declarations]
```

## union_slot_today.cpp and union_slot_trivial.cpp

| file | compiler | result |
|---|---|---|
| `union_slot_today.cpp` | g162, gsnapshot, clang2210 | `label=w-gizmo sizeof(slot<Impl>)=72 trivially default constructible: 0` |
| `union_slot_trivial.cpp` | gsnapshot | `label=w-gizmo sizeof(slot<Impl>)=72 trivially default constructible: union 1, slot 1` |
| `union_slot_trivial.cpp` | g162 | `error: union member 'trivial_storage<Impl>::value' with non-trivial 'constexpr Impl::Impl()'` and `error: use of deleted function 'slot<Impl>::slot()'` |
| `union_slot_trivial.cpp` | clang_trunk, `-stdlib=libc++` | `error: call to implicitly-deleted default constructor of 'slot<Impl>'` |

Both slots pass a `static_assert` that constructs, reads and destroys an `Impl` with two `std::string` members in
constant evaluation. A separate probe (not part of the examples, because it tests feature macros) printed
`__cpp_trivial_union=202603` on gsnapshot and no such macro on g162 or clang_trunk. No compiler on Compiler Explorer
defines `__cpp_lib_uninitialized`. That is expected: P3074R7 is titled "trivial unions (was `std::uninitialized<T>`)",
and its adopted design changes the language rule instead of adding the library type.

## Why neither union is a pimpl buffer

A union member needs a complete type. The header's view of a pimpl is:

```cpp
struct Impl;
template <class T> class slot { union { T value; }; };
class W { slot<Impl> s; };
```

g162 and gsnapshot reject it with `error: 'slot<T>::<unnamed union>::value' has incomplete type`; clang_trunk with
`error: field has incomplete type 'Impl'`. The header can only hold bytes of a size it is told, which is the
`alignas(Impl)`-free form of the second line above: `alignas(N) std::array<std::byte, M>`, then placement new and
`std::launder` in the .cpp, as in episode 1's `size_in_header.cpp`.

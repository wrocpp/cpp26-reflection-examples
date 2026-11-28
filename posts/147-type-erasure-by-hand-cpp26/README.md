# Sean Parent's type erasure by hand, with C++26

Companion to episode 3 of the wro.cpp series "Pimpl and type erasure in C++26". A value type `drawable` holds any type
that has `draw`, `area` and `scale`, copies like a value, and asks for no base class. The idiom is the one Sean Parent
presents in his talk [Better Code: Runtime Polymorphism](https://www.youtube.com/watch?v=QGcVXgEVMJg): a private
interface (`concept_t`), a class template that implements it for any `T` (`model<T>`), and a small buffer. The examples
contain no macros.

- `examples/erasure_by_hand.cpp`: the `drawable`, a 24-byte inline buffer with a heap fallback, and one accessor written
  with deducing this. Compiler Explorer (g162, `-std=c++26 -O1`): https://godbolt.org/z/13xaWax5K
- `examples/library_small_buffers.cpp`: what `std::function`, `std::any`, `std::move_only_function` and
  `std::copyable_function` keep inline in libstdc++ 16.2. Compiler Explorer (g162, `-std=c++26 -O1`):
  https://godbolt.org/z/K4GjeqdYE

All Compiler Explorer runs are from 2026-11-28. Every default build exits 0.

## erasure_by_hand.cpp

On g162, gsnapshot and clang2210 (`-std=c++26 -O1`):

```text
circle square circle total area 22.28
inline: circle 1, square 0; sizeof(drawable) 32
allocations to copy the row of three: 3
```

`model<Circle>` (a vtable pointer and a `double`, 16 bytes) fits in the 24-byte buffer. `model<Square>` holds a
`std::vector` as well and does not, so it lives on the heap. The copy of the row allocates three times: the vector's
buffer, the `Square` model, and the `Square`'s history. The two circles cost nothing. The sizes are those of x86-64 with
libstdc++, which all three compilers used. g162 with `-Wall -Wextra -fsanitize=address,undefined` gives the same output and only the
`-Wmismatched-new-delete` warning on the replaced operators, which the link leaves out.

The deducing-this accessor:

```cpp
template <class Self>
auto&& self(this Self&& me) {
  return std::forward_like<Self>(*me.object_);
}
```

`object_` is a `concept_t*`, and a pointer member does not pass the constness of `drawable` on to what it points to.
Through `self()` a `const drawable` gets a `const concept_t&`, so `draw` and `area` (const) can only call const
functions of the model, and `scale` (non-const) reaches the non-const one. The accessor sits at the top of the class:
GCC and clang reject a call to a function with a deduced return type before its definition (`error: invalid use of
'auto'` on g162, `function 'self<const drawable &>' with deduced return type cannot be used before it is defined` on
clang2210).

## library_small_buffers.cpp

On g162 and gsnapshot:

| wrapper | sizeof | allocations for a callable of 8 / 16 / 24 / 32 bytes |
|---|---|---|
| `std::function<void()>` | 32 | 0 0 1 1 |
| `std::any` | 16 | 0 1 1 1 |
| `std::move_only_function<void()>` | 40 | 0 0 0 1 |
| `std::copyable_function<void()>` | 40 | 0 0 0 1 |

libstdc++ 16.2 keeps 16 bytes inline in `std::function`, 8 in `std::any` and 24 in the two C++23/C++26 wrappers. The
standard fixes none of these sizes. clang_trunk with `-stdlib=libc++` has neither `std::move_only_function` nor
`std::copyable_function` (`error: no member named 'move_only_function' in namespace 'std'`).

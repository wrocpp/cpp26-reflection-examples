# Link order can remove an enforced contract

One inline function with a precondition is included by two files. `strict.cpp` is built with
`-fcontract-evaluation-semantic=enforce` and `main.cpp` with `ignore`. The same two object files are
linked twice, in the two orders. The linker keeps one copy of the function, so the order decides
whether the check is in the program.

The problem is described in [P4502R0](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2026/p4502r0.html)
(Ville Voutilainen, 2026-12-15). This is an independent reproduction on the released compiler.

## Files

| file | built with | role |
|---|---|---|
| `examples/quantity.hpp` | - | `accept_quantity`, `inline`, `noinline`, `pre(quantity > 0)` |
| `examples/main.cpp` | `ignore` | calls it, then calls the other file |
| `examples/strict.cpp` | `enforce` | calls it |
| `examples/CMakeLists.txt` | - | `ignore_first` and `enforce_first` from the same two objects |

```sh
cmake -S examples -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/ignore_first        # valid quantity, exit 0
./build/enforce_first       # valid quantity, exit 0
./build/ignore_first bad    # -1 gets through both calls, exit 0
./build/enforce_first bad   # terminated at the first call, exit 134
```

## Observed, 2026-12-23, Compiler Explorer

Compilers: `g162` (GCC 16.2.0, GNU ld 2.44) and `gsnapshot` (GCC 17.0.0 trunk of 2026-12-23, GNU ld
2.47), x86-64 Linux. Compile options as CMake passed them:
`-O3 -DNDEBUG -std=c++26 -fcontracts -fcontract-evaluation-semantic=<enforce|ignore>`, linked with
`-lstdc++exp`. Both compilers gave the same results.

`./ignore_first bad`, exit 0:

```text
main.cpp (ignore) passes -1
  accepted -1
strict.cpp (enforce) passes -1
  accepted -1
```

`./enforce_first bad`, exit 134:

```text
main.cpp (ignore) passes -1
contract violation in function int accept_quantity(int) at /app/quantity.hpp:4: quantity > 0
[assertion_kind: pre, semantic: enforce, mode: predicate_false, terminating: yes]
terminate called without an active exception
Program terminated with signal SIGABRT (6)
```

With no argument both programs print the quantity 3 twice and exit 0.

Live on GCC 16.2 (CMake project, the argument `bad` is set):

- ignore first: https://godbolt.org/z/6Toqo6Pc5
- enforce first: https://godbolt.org/z/fWTabcPdv

### Which copy the linker kept

Both object files define `_Z15accept_quantityi` as a weak symbol in a COMDAT group of the same name.
Disassembly of the two linked programs (Compiler Explorer, binary mode):

```asm
; enforce_first                          ; ignore_first
accept_quantity(int):                    accept_quantity(int):
    mov    eax,edi                           mov    eax,edi
    test   edi,edi                           ret
    jle    <handler call>
    ret
```

In both programs `main` and `accept_in_strict_file` use that single function.

## Variants

Each row is an edit of the files above, run with the argument `bad` on both compilers. "Order
decides" means the two programs behaved differently.

| edit | build type | order decides |
|---|---|---|
| none | Release | yes: exit 134 or 0 |
| none | Debug | yes |
| `[[gnu::noinline]]` removed (the call is inlined) | Release | no: `strict.cpp` terminates, `main.cpp` accepts |
| `[[gnu::noinline]]` removed | Debug | yes |
| `enforce` changed to `observe` | Release | yes: two reports or none, both exit 0 |
| `enforce` changed to `quick_enforce` | Release | yes: exit 134 or 0 |
| `pre` changed to `contract_assert` in the body | Release | yes |
| both files `enforce` | Release | no: both terminate |
| both files `ignore` | Release | no: both exit 0 |
| `-flto -Wodr -Wlto-type-mismatch -Werror` added to compile and link | Release | yes, and no ODR diagnostic |
| `-fcontracts-conservative-ipa` added to both files | Release | yes |
| `-fuse-ld=gold` added to the link (GNU gold 1.16) | Release | yes |
| `-fcontracts-client-check=pre` added to `strict.cpp` | Release | the call in `strict.cpp` is checked in both orders |
| the same, `noinline` removed | Debug | the call in `strict.cpp` is checked in both orders |
| `-fcontracts-client-check=pre` on `strict.cpp`, and both files call through a second inline function | Release | yes: with `main.cpp.o` first, nothing is checked and the program exits 0 |

The first two client-check rows were also run with `main.cpp` calling `strict.cpp` first, so that the
call in `strict.cpp` is reached in both programs. The second inline function of the last row was added
to `quantity.hpp`:

```cpp
[[gnu::noinline]] inline int forward_quantity(int quantity)
{
    return accept_quantity(quantity);
}
```

`strict.cpp` and `main.cpp` then call it in place of `accept_quantity`. So the caller-side check
protects a direct call from a function that only one object file defines, and not a call made inside a
shared inline function. Some trunk builds hit the Compiler Explorer time limit
and were repeated.

## The proposed options

`-fcontract-variant-mangling` (P4502R0) and `-fcontract-uniform-check=full` (P4521R0) are rejected as
unrecognized by `g162` and `gsnapshot`. Both exist in the GCC fork that Compiler Explorer lists as
`gcontracts-p4324-trunk`. Run on 2026-12-23 with these files:

| added to both files | `enforce_first bad` | `ignore_first bad` |
|---|---|---|
| nothing | exit 134 at the call in `main.cpp` | exit 0 |
| `-fcontract-variant-mangling` | exit 134 at the call in `strict.cpp` | exit 134 at the call in `strict.cpp` |
| `-fcontract-uniform-check=full` | links, exit 134 | links, exit 0 |

## Finding a mixed build

With `CMAKE_EXPORT_COMPILE_COMMANDS` on (the example sets it):

```sh
jq -r '.[] | [.command | scan("-fcontract-evaluation-semantic=[a-z_]+")]
       | last // "no flag (default)"' build/compile_commands.json | sort | uniq -c
```

For this project it prints one `enforce` and one `ignore`. The last flag on a command wins, and a
command without the flag enforces (both checked on `g162`). The file lists only what this build
compiles, so prebuilt libraries do not appear.

## Not run

Other compilers, `lld`, `mold`, MSVC, macOS, and shared libraries.

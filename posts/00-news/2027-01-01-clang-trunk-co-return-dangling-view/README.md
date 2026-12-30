# Clang trunk warns when co_return hands out a view of a local

Post: https://wrocpp.github.io/posts/clang-trunk-co-return-dangling-view/

Clang change: llvm/llvm-project commit 5c2e82efea (pull request 249229, merged 18 December 2026).
All runs: Compiler Explorer, x86-64, 30 December 2026, `-std=c++23`.
`clang_trunk` reported 24.0.0git. Compiler Explorer served two builds that day,
commits b2a02fa0943d and 9df31eddf421, both after the change. Trunk is unreleased.

| file | what it shows |
|---|---|
| `examples/01_view_of_a_local.cpp` | the same coroutine with and without `[[clang::lifetime_capture_by_this]]` |
| `examples/02_view_of_a_parameter.cpp` | a view of a by-value parameter: valid while the task lives, dangling after |
| `examples/03_generic_promise.cpp` | the annotation on `T` is quiet, on `const T&` it warns on correct code |
| `examples/04_view_of_a_temporary.cpp` | a view of a temporary, which Clang 23.1 already reports |

Every file exits 0 with no argument.

## Warnings with `-Wall -Wextra -Wlifetime-safety`

| file | clang_trunk | Clang 23.1.0, 23.1.8 | Clang 22.1.0 |
|---|---|---|---|
| 01 | 1 (`-Wlifetime-safety-return-stack-addr`, the annotated coroutine) | none | unknown flag, unknown attribute |
| 02 | 1 (`parameter 'name' is returned`) | none | unknown flag, unknown attribute |
| 03 | 2 (both coroutines that use the `const T&` promise) | none | unknown flag, unknown attribute |
| 04 | 2 (`-Wdangling-capture` and `-Wlifetime-safety-return-stack-addr`) | 1 (`-Wdangling-capture`) | unknown flag, unknown attribute |

Without `-Wlifetime-safety`, trunk is silent on files 01, 02 and 03. It still prints `-Wdangling-capture` on file 04.

The warning from file 01, without the file and line prefix:

```text
warning: stack memory associated with local variable 'local' is returned [-Wlifetime-safety-return-stack-addr]
    co_return local;  // Clang trunk warns here
              ^~~~~
note: returned here
```

## AddressSanitizer, `clang_trunk`, `-O1 -g -fsanitize=address`

| file and argument | result |
|---|---|
| 01, none | prints the literal, exit 0 |
| 01 `annotated` | heap-use-after-free |
| 01 `plain` | heap-use-after-free |
| 02, none | prints the name, exit 0 |
| 02 `bug` | heap-use-after-free |
| 03, none | four correct lines, exit 0 |
| 04 `bug` | heap-use-after-free |

## Compiler Explorer

- File 01, argument `annotated`, with the sanitizer: https://godbolt.org/z/xE47s13Yf
- File 02 with the sanitizer (set the argument to `bug`): https://godbolt.org/z/fP1vYG19e
- File 03: https://godbolt.org/z/7Y9cTbGqh

The files are marked `verify: ce-only`: the repository container does not have this Clang.
Not tried: GCC, MSVC, lazy tasks.

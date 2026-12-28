# What __cplusplus and __cpp_contracts print before the second C++26 ballot

The editors' report [N5071](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2026/n5071.html)
(2026-12-15) sets `__cplusplus` to 202611L for the revised C++26 draft. These files print what
compilers report. C++26 is still a draft.

## Files

| file | build | what it shows |
|---|---|---|
| `examples/language-version.cpp` | `-std=c++26` | `__cplusplus` and three tests against it |
| `examples/contracts-macro.cpp` | `-std=c++26 -fcontracts` | `__cpp_contracts`, `__cpp_lib_contracts` (GCC only) |
| `examples/enforced-label.cpp` | `-std=c++26 -fcontracts -fcontract-evaluation-semantic=ignore` | the P4451R2 label (GCC trunk only) |

## Observed, 2026-12-28, Compiler Explorer

Builds: GCC 16.2 (`g162`), GCC trunk 17.0.0 20261228 (`gsnapshot`), Clang 23.1 (`clang2310`),
Clang trunk 24.0.0git b2a02fa (`clang_trunk`). Warnings `-Wall -Wextra` on all runs.

`language-version.cpp`, exit 0 everywhere:

| compiler | `__cplusplus` | `> 202302L` | `== 202603L` | `>= 202611L` |
|---|---|---|---|---|
| GCC 16.2 | 202400 | yes | no | no |
| GCC trunk | 202611 | yes | no | yes |
| Clang 23.1, Clang trunk | 202400 | yes | no | no |

`contracts-macro.cpp`, with and without `-fcontracts`: GCC 16.2 prints 202502 twice, GCC trunk
prints 202611 twice. Both Clang builds stop with `use of undeclared identifier '__cpp_contracts'`.

`enforced-label.cpp` on GCC trunk exits 0:

```text
unlabelled(-1) returns -1
labelled(1) returns 1
```

With the argument `bad` it exits 134:

```text
unlabelled(-1) returns -1
labelled(1) returns 1
terminate called without an active exception
Program terminated with signal SIGABRT (6)
```

It also built and printed the same two lines without `-fcontracts`. GCC 16.2 rejects it: the
`static_assert` fails and the label gives `expected '(' before '<' token`.

## Links

- language version: [GCC 16.2](https://godbolt.org/z/913W1x9ET), [GCC trunk](https://godbolt.org/z/Y3ovEWGc3)
- contracts macros: [GCC 16.2](https://godbolt.org/z/65K6WfEdj), [GCC trunk](https://godbolt.org/z/v5qqWKd18)
- label: [GCC trunk](https://godbolt.org/z/ccxToxqzo)

Trunk links follow the compiler, so a later run can print something else.

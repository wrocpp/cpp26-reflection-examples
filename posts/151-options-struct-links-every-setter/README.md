# At -Os, an options struct links every setter

Companion to the wro.cpp short "At -Os, an options struct links every setter". A function that applies an
aggregate of optional members tests each member at run time, so each branch names its setter and the linker keeps them all.
A template that takes the member names as template arguments names only their setters. The examples contain no macros, and
every default build below exits 0.

- `examples/options_struct_links_every_setter.cpp`: both forms side by side. `apply()` takes a `dial_options` struct of six
  optional members; `set<&dial_options::value>(w, v)` takes the members as template arguments.
  - Compiler Explorer, assembly (armug1620, ARM GCC 16.2.0, `-std=c++26 -mcpu=cortex-m4 -mthumb -Os`):
    https://godbolt.org/z/YP4PbcGEh
  - Compiler Explorer, run (g162, `-std=c++26 -Os`): https://godbolt.org/z/e64qzdTG8
- `examples/struct_only.cpp`: a program that sets one member through the struct and nothing else.
- `examples/struct_only_inlined.cpp`: the same with `[[gnu::always_inline]]` on `apply()`.
- `examples/names_only.cpp`: a program that sets one member by naming it, and nothing else.

The setters are `[[gnu::noipa]]`, so they stay calls, as the functions of a library in another file do. Without it GCC may
inline a setter's body into its caller, and the assembly would no longer show which setters a form names.

All Compiler Explorer results were taken on 2026-11-29. The links were checked byte for byte against the files with
`https://godbolt.org/api/shortlinkinfo/<id>`.

## Output

`g++ -std=c++26 -Os options_struct_links_every_setter.cpp`, on g162 and gsnapshot, also with `-O2` and with `-Wall -Wextra`
(no warnings):

```text
dial 1: value 60
dial 1: min 0
dial 1: max 240
dial 2: value 60
dial 2: min 0
dial 2: max 240
```

`struct_only.cpp` and `struct_only_inlined.cpp` print `dial 1: value 60`; `names_only.cpp` prints `dial 2: value 60`. All
exit 0 on g162 and gsnapshot with `-std=c++26 -Os -Wall -Wextra` and on g162 with `-std=c++26 -O2`.

## The assembly (armug1620, `-Os`)

The calls in each function, from the assembly view of https://godbolt.org/z/YP4PbcGEh:

| function | calls |
|---|---|
| `ui::apply(widget*, dial_options const&)` | `set_value`, `set_min`, `set_max`, `set_width`, `set_height`, `set_rotation` |
| `by_struct(widget*, int)` | `apply` (it first writes the 48-byte struct on the stack) |
| `by_struct_range(widget*, int)` | `memset`, `apply` |
| `by_name(widget*, int)` | `set_value` (one branch instruction) |
| `by_names(widget*, int)` | `set_min`, `set_max` |

With `-O2` or `-O3` instead of `-Os`, GCC inlines `apply()` into `by_struct` and drops the branches of the members that were
not written: `by_struct` becomes a branch to `set_value`, as `by_name` is.

Sizes of the functions in the object file (`arm-none-eabi-nm -S`, `-Os`): `apply` 86 bytes, `by_struct` 44, `by_struct_range`
56, `by_names` 24, `by_name` 4, each setter 16.

## What a link keeps (local run)

This step ran locally on 2026-11-29, not on Compiler Explorer: arm-none-eabi-g++ 16.2.0 (Homebrew), with newlib and libstdc++
from the sysroot that lvgl26's `tools/arm-toolchain.sh` builds. `$SYSROOT` below is that sysroot.

```sh
arm-none-eabi-g++ -isystem $SYSROOT/include/c++/16.2.0 -isystem $SYSROOT/include/c++/16.2.0/arm-none-eabi \
  -isystem $SYSROOT/include -std=c++26 -mcpu=cortex-m4 -mthumb -Os -fno-exceptions -fno-rtti \
  -B$SYSROOT/lib -L$SYSROOT/lib -ffunction-sections -fdata-sections -Wl,--gc-sections \
  -specs=$SYSROOT/lib/nosys.specs struct_only.cpp -o struct_only.elf
arm-none-eabi-nm -C struct_only.elf | grep -c 'ui::set_'
arm-none-eabi-size struct_only.elf
```

| program | options | setters in the ELF | `apply` in the ELF | text |
|---|---|---|---|---|
| `struct_only.cpp` | `-Os` | 6 | yes | 4,515 |
| `struct_only_inlined.cpp` | `-Os` | 1 | no | 4,212 |
| `names_only.cpp` | `-Os` | 1 | no | 4,212 |
| all three | `-O2` | 1 | no | 4,212 |

data is 100 and bss 360 in every row. The linker prints warnings that `_close`, `_fstat`, `_isatty`, `_lseek`, `_read` and
`_write` are stubs (nosys.specs); they do not change the counts. The programs were linked, not run.

## Limits

- One call site with a constant struct. A program with many call sites, or a struct whose members are written at run time,
  was not measured here. With `always_inline`, every call site gets its own copy of `apply()` before the branches fold.
- The six setters take an `int` each. A real widget has setters of several types; the template form then needs one value type
  per member, as lvgl26's `set<"value", "range">` has.

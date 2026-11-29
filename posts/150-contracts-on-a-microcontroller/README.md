# Contracts on a microcontroller

Companion to the wro.cpp short "What a C++26 contract check costs on a microcontroller". With GCC 16.2 and the default
`enforce` semantic, every checked contract keeps a violation record and a source location in `.data`, which is RAM on a
microcontroller, and the full function name in `.rodata`. The examples show that in the assembly for a Cortex-M4, show
that moving a check out of a template keeps one record instead of one per instantiation, and measure what
`quick_enforce` links. The examples contain no macros, and every default build below exits 0.

- `examples/records_per_template.cpp`: one `pre` in a function template with four instantiations.
  Compiler Explorer, assembly view (armug1620, `-std=c++26 -mcpu=cortex-m4 -mthumb -Os -fcontracts -fno-exceptions -g0`):
  https://godbolt.org/z/EjPrTWYoK
  The same file with `-fcontract-evaluation-semantic=quick_enforce` added: https://godbolt.org/z/rvae4hq8o
- `examples/check_outside_template.cpp`: the same check written once in a plain function that the template calls.
  Compiler Explorer, assembly view (armug1620, same options as the first link): https://godbolt.org/z/hrjcc3vKP
- `examples/link-sizes.sh`: links `records_per_template.cpp` four ways with a local arm-none-eabi GCC 16.2 and prints the sizes.

armug1620 is ARM GCC 16.2.0 (arm-unknown-eabi) on Compiler Explorer. All Compiler Explorer results were taken on 2026-11-29.

## records_per_template.cpp

Default build on a host: `g++ -std=c++26 -fcontracts records_per_template.cpp`. It prints nothing and exits 0 on g162
(x86-64 GCC 16.2).

On armug1620 with the options above, the assembly has four records in `.data`, each a 20-byte `.Lcontract_violationN`
and a 16-byte `.Lsrc_locN`: 144 bytes of RAM for four checks. `.rodata.str1.1` holds the predicate once, the file name
once, and four function names:

```text
.ascii  "value >= 0\000"
.ascii  "/app/example.cpp\000"
.ascii  "int {anonymous}::scaled(int) [with int Scale = 7]\000"
.ascii  "int {anonymous}::scaled(int) [with int Scale = 5]\000"
.ascii  "int {anonymous}::scaled(int) [with int Scale = 3]\000"
.ascii  "int {anonymous}::scaled(int) [with int Scale = 2]\000"
```

Each failed check calls `handle_contract_violation` with the address of its record, then `__tu_terminate_wrapper()`,
which calls `std::terminate()`.

With `-fcontract-evaluation-semantic=quick_enforce` the assembly has no `.data` section, no string and no call of
`handle_contract_violation`. A failed check calls `__tu_terminate_wrapper()` only.

## check_outside_template.cpp

Default build on a host: `g++ -std=c++26 -fcontracts check_outside_template.cpp`. It prints nothing and exits 0 on g162.

On armug1620 with the same options, `.data` holds one record and one source location (36 bytes), and the strings are:

```text
.ascii  "value >= 0\000"
.ascii  "/app/example.cpp\000"
.ascii  "void {anonymous}::check_non_negative(int)\000"
```

With `-fmacro-prefix-map=/app/=` added, the file name becomes `example.cpp` (scratch run on armug1620, not minted).

## link-sizes.sh: what each semantic links

Compiler Explorer cannot link this target with these options: the armug1620 link stops with
`Unknown destination type (ARM/Thumb)` against `libstdc++.a(eh_terminate.o)`. The table comes from a local link instead:
arm-none-eabi-g++ 16.2.0 (Homebrew) with a newlib and libstdc++ sysroot built by lvgl26's `tools/arm-toolchain.sh`,
`-std=c++26 -Os -fcontracts -fno-exceptions -fno-rtti -ffunction-sections -fdata-sections`, linked with
`--specs=rdimon.specs -Wl,--gc-sections`, on 2026-11-29. The programs were linked, not run.

| variant | extra options | text | data | bss | exception run-time symbols |
|---|---|---|---|---|---|
| ignore | `-fcontract-evaluation-semantic=ignore` | 3,026 | 392 | 524 | 0 |
| enforce | none | 15,061 | 552 | 584 | 47 |
| quick | `-fcontract-evaluation-semantic=quick_enforce` | 14,697 | 408 | 584 | 47 |
| quick-abort | quick, plus `-Wl,--defsym=_ZSt9terminatev=abort` | 3,250 | 392 | 524 | 0 |

- `enforce` with the standard library's violation handler links the exception run-time: 12,035 more bytes of text
  and 160 more bytes of data than `ignore`. 144 of the 160 are the four records.
- `quick_enforce` drops the records, but its call of `std::terminate` still links the exception run-time.
- With `std::terminate` defined as newlib's `abort`, the four checks cost 224 bytes of text and no data. Defining
  `std::terminate` this way is outside the standard (it is not a replaceable function). It belongs to a bare-metal
  toolchain that builds with `-fno-exceptions`, not to a library.

A scratch variant that defines `handle_contract_violation` in the same file as a call of `std::abort()` links no
exception run-time with `enforce`. GCC inlines that handler into each check, which then calls `abort`, and the
assembly keeps no record. lvgl26's handler prints the comment of the record before it calls `abort`, so its records stay.

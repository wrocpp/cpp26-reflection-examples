# A text you cannot read is a compile error

Companion to the wro.cpp post on CppReflectUI's contrast check (episode 3, 29 December 2026). CppReflectUI is a C++26
framework over LVGL, written by Filip Sajdak, who runs wro.cpp. This example uses neither. It is a model of the
technique, and it is not the library's code.

The model is a constant tree of boxes and labels. A walk carries the ground and the text colour down the tree and takes
the contrast of every label as WCAG 2.2 defines it. The same `constexpr` walk runs in the compiler, for a
`static_assert`, and at run time, for the printout. The message of the assertion is built at compile time.

- `examples/contrast_model.cpp`: two screens. One has `#1565c0` under a white label and is asserted to pass. One has
  LVGL's default blue, `#2196f3`, and is asserted to be refused, so the default build compiles and exits 0.
  - Compiler Explorer, run (g162, `-std=c++26`): https://godbolt.org/z/36zrehseE

The example contains no macros.

All Compiler Explorer results were taken on 2026-12-23. The link was checked byte for byte against the file with
`https://godbolt.org/api/shortlinkinfo/36zrehseE`.

## Output

`g++ -std=c++26 contrast_model.cpp`, on g162 (GCC 16.2) and gsnapshot (GCC trunk); also on g162 with
`-Wall -Wextra -Wpedantic` (no warnings):

```text
darker blue
  Printer  #212121 on #f5f5f5 is 14.7 to 1
  Print    #ffffff on #1565c0 is 5.7 to 1
LVGL's blue
  Printer  #212121 on #f5f5f5 is 14.7 to 1
  Print    #ffffff on #2196f3 is 3.1 to 1, refused
```

## The failing message

A copy of the file with `lvgl_blue` in place of `darker_blue` in `fixed_parts` does not compile. g162,
`-std=c++26`, 2026-12-23:

```text
error: static assertion failed: model: the label 'Print' cannot be read: #ffffff on #2196f3 is a contrast of 3.1, and text needs 4.5. Change its text colour or its ground.
```

## Limits

- The message is the model's. CppReflectUI's messages are worded differently and are pinned by its own tests.
- One state and opaque grounds only. The library also checks pressed, checked and focused states, half-transparent
  grounds, themes and parts of widgets.
- `std::pow` in a constant expression is what GCC 16.2 accepts here. The library uses `__builtin_pow`.

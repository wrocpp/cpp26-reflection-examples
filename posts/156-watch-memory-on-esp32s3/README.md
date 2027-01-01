# Where a watch's memory goes on an ESP32-S3

Companion to the wro.cpp post on the memory of the CppReflectUI watch (episode 4, 5 January 2027). CppReflectUI is a
C++26 framework over LVGL, written by Filip Sajdak, who runs wro.cpp. This example uses neither.

- `examples/memory_sections.cpp`: one object for each way of declaring static data, to be read with `readelf` and `nm`.
  - Compiler Explorer, object file (esp32s3g20260609, Xtensa ESP32-S3 GCC 16.1.0,
    `-std=c++26 -O2 -fdata-sections -fno-exceptions`): https://godbolt.org/z/zE4Wr8fPK
  - Compiler Explorer, run on a host (g162, `-std=c++26 -O2`): https://godbolt.org/z/hY7a6Pd7s

The example contains no macros. All results were taken on 2026-12-24. Both links were checked byte for byte against the
file with `https://godbolt.org/api/shortlinkinfo/<id>`. Compiler Explorer cannot run Xtensa code, and nothing here ran
on a chip.

## Sections on ESP32-S3 GCC 16.1.0

`readelf -S -W`, the rows of the example's objects (sizes are hexadecimal):

```text
.rodata.name_fixed    PROGBITS  000004   A
.data.name_loose      PROGBITS  000004  WA
.bss.revision_const   NOBITS    000004  WA
.ext_ram.bss          PROGBITS  020000  WA
.bss.tile_internal    NOBITS    020000  WA
.data.ramp_constinit  PROGBITS  000200  WA
.rodata.ramp_const    PROGBITS  000200   A
.data.strap_register  PROGBITS  000004  WA
.ctors                PROGBITS  000004  WA
```

`ramp_unused` has no section and no symbol. `.ctors` holds the address of the function that writes `revision_const`.

`.ext_ram.bss` is `PROGBITS` in the object file: the name does not begin with `.bss`, which is the likely reason the zeros are stored there.
ESP-IDF's linker script declares the output section `NOLOAD`.

## The failing lines

A copy of the file with this line added does not compile (esp32s3g20260609, `-std=c++26 -O2`):

```cpp
constinit const std::uint32_t revision_checked = read_strap();
```

```text
error: 'constinit' variable 'revision_checked' does not have a constant initializer
error: call to non-'constexpr' function 'uint32_t read_strap()'
```

A copy with `constinit tile tile_external{};` under the same attribute compiles with a warning on the ESP32-S3 compiler:

```text
warning: only uninitialized variables can be placed in a '.bss' section
```

ARM GCC 16.2.0 (armug1620, `-mcpu=cortex-m4`) gave no warning for that copy.

## Run on a host

g162 (GCC 16.2), `-std=c++26 -O2`, also with `-Wall -Wextra` (no warnings):

```text
ramp_const     512 bytes
ramp_constinit 512 bytes
tile_internal  131072 bytes
tile_external  131072 bytes
revision_const 3
```

## Limits

- An object file has input sections. The memory that each one reaches is decided by the linker script and the
  project's build settings, and this example does not link.
- The watch is built with GCC 16.2.0 from ESP-IDF's tools. Compiler Explorer's ESP32-S3 compiler is GCC 16.1.0.

# Where did my flash go?

Companion to the wro.cpp flagship "Where did my flash go? Finding 36 KB in a C++ firmware". The post walks through the
method I used on the Cortex-M4 slice of lvgl26: sizes per object, the link map summed by object and section, the largest
symbols, the call-graph closure, one A/B build per change, fixed cost against cost per widget, and a size gate. This
directory holds the scripts, a sample firmware small enough to read, the tests that run the scripts on it, and a
Compiler Explorer demo.

lvgl26 is written by Filip Sajdak, who runs wro.cpp.

The before and after numbers of lvgl26 that the posts quote, with the builds that produced them, are in
[RESULTS.md](RESULTS.md) (rows 1 to 6).

| path | what it is |
|---|---|
| `examples/where_flash_goes.cpp` | The demo: three sources of size in one object file, and how nm, readelf and strings name them. |
| `tools/mapagg.py` | Sums a GNU ld map by source (object or archive) and kind (text, rodata, data, bss). One map, or two and their difference. |
| `tools/symdiff.py` | Compares the symbols of two builds (`nm -S` listings, or two ELFs with `--nm`). |
| `tools/closure.py` | Estimates the code that only some functions keep alive, from `objdump -d` and `objdump -s`. |
| `tools/sizegate.py` | Fails when flash or RAM grows past a budget in bytes, and optionally when the gap to a reference program grows. |
| `sample/` | A bare-metal firmware in two versions, `before` and `after`, with every tool input committed. |
| `tests/test_tools.py` | Runs the four scripts on `sample/` and checks what they report. |
| `RESULTS.md` | lvgl26 before and after the size fixes, against the same screen in C: the numbers the posts cite. |

The scripts need Python 3 (tested with 3.15) and nothing else. They read text that binutils prints, so they work for any target
whose `objdump` and `nm` you have. The tests need no ARM toolchain:

```sh
python3 -I -m unittest discover -s posts/152-where-did-my-flash-go/tests -v
```

On 2026-11-29 the 17 tests passed with Python 3.15 on macOS.

## The demo on Compiler Explorer

`examples/where_flash_goes.cpp` holds a 64-entry table twice, once without `const` and once with it, and a function template
that reports its own name, instantiated three times. It contains no macros.

- ARM GCC 16.2.0 (`armug1620`), `-std=c++26 -mcpu=cortex-m4 -mthumb -Os -fno-exceptions`, compiled to a binary object,
  with the tools nm (`-S --size-sort -C`), readelf (`-S -W`) and strings (`-a`): https://godbolt.org/z/aWqaoYbP7
- x86-64 GCC 16.2 (`g162`), `-std=c++26 -Os`, runs and exits 0: https://godbolt.org/z/zbzMEzd8M

Both links were minted on 2026-11-29 and their source compared byte for byte with this file. The ARM link also keeps the
binary-object filter and the three tools.

What the ARM object shows (nm, sizes in hex):

```text
00000001 0000001c W unsigned char demo::at_or_report<unsigned char, 8u>(...)
00000001 0000001c W long demo::at_or_report<long, 8u>(...)
00000001 0000001c W unsigned short demo::at_or_report<unsigned short, 64u>(...)
00000001 00000078 T main
00000000 00000080 D demo::ramp_in_ram
00000018 00000080 R demo::ramp_in_flash
```

- `ramp_in_ram` is 128 bytes in `.data` (type `D`): flash for the initial image, and RAM for the copy. `ramp_in_flash` holds
  the same values in `.rodata` (type `R`): flash only. The only difference in the source is `constinit` against `const`.
- Each instantiation of `at_or_report` is its own 28 bytes of code (`0x1c`).
- readelf shows `.rodata.str1.1` at 0x2bc = 700 bytes. strings lists the three names that the function reports. They are
  205, 199 and 194 bytes with their terminating null: 598 bytes of names for 84 bytes of code. The other 102 bytes are the
  three `printf` formats.

What the x86-64 run prints (first 200 characters of each name line):

```text
reported from: T demo::at_or_report(const std::array<_Tp, _Nm>&, std::size_t, report_fn) [with T = short unsigned int; long unsigned int N = 64; std::size_t = long unsigned int; report_fn = void (*)(s
reported from: T demo::at_or_report(const std::array<_Tp, _Nm>&, std::size_t, report_fn) [with T = unsigned char; long unsigned int N = 8; std::size_t = long unsigned int; report_fn = void (*)(std::ba
reported from: T demo::at_or_report(const std::array<_Tp, _Nm>&, std::size_t, report_fn) [with T = int; long unsigned int N = 8; std::size_t = long unsigned int; report_fn = void (*)(std::basic_string
table bytes: 128 in .data, 128 in .rodata
name bytes: 623 for 3 instantiations
```

The names are longer on x86-64 (623 bytes) because `std::size_t` is spelled `long unsigned int` there. GCC trunk
(`gsnapshot`) printed the same and exited 0.

## The sample firmware

`sample/src/` is a widget library (`libwidget.a`: six setters, and `apply`, which takes an options struct with one optional
member per property) and two programs. `before.cpp` sets one value through the options struct; `after.cpp` calls the one
setter it needs. Both also call `set_hidden` through a function pointer in `.data`. `sample/src/build.sh` rebuilds every
file in `sample/` with arm-none-eabi GCC (16.2.0 was used); it needs no C library and no C++ library.

| program | text | data | bss | flash |
|---|---|---|---|---|
| before | 356 | 36 | 0 | 392 |
| after | 126 | 36 | 0 | 162 |

The commands, from this directory, and what they print:

```sh
python3 -I tools/mapagg.py sample/before.map sample/after.map
python3 -I tools/symdiff.py sample/before.nm sample/after.nm
python3 -I tools/closure.py sample/before.dis --words sample/before.hex --root _ZN6sample5applyERNS_6widgetERKNS_7optionsE
python3 -I tools/sizegate.py sample/budget.json sample/after.size
```

```text
source                                       kind                     A         B     B - A
libwidget.a                                  text                   196        22      -174
before.o                                     rodata                  52         0       -52
...
added 0 symbols, 0 bytes
removed 6 symbols, 226 bytes
resized 1 symbols, -4 bytes
...
roots: 1; reachable only through them: 6 symbols, 192 bytes
...
ok    after.elf flash: 162 (+0 against 162)
ok    after.elf ram: 36 (+0 against 36)
```

The closure lists `set_value` among the six, and the after build keeps it, because `after.cpp` calls it directly. The
estimate answers "what does only `apply` keep alive", not "what will my change remove". Without `--words` it also lists
`set_hidden`, which the pointer in `.data` keeps alive: that is the over-count the option exists for.

## The same scripts on lvgl26

These runs read the builds that the post measures (lvgl26 at `03496b8` before and `3a23a478` after, arm-none-eabi GCC
16.2.0, preset `arm-m4`, LVGL v9.6.0). [RESULTS.md](RESULTS.md) describes those builds. The builds are local and not in this repository. I ran the scripts on 2026-11-29.

`mapagg.py` on the link maps of the shipped slice, before and after (first rows):

```text
source                                       kind                     A         B     B - A
slice.cpp.obj                                rodata               19254      2082    -17172
slice.cpp.obj                                text                 13688      2404    -11284
liblvgl.a                                    text                221056    216834     -4222
slice.cpp.obj                                data                  4040         8     -4032
```

The map charges a merged string pool to the first object that contributes to it. After the change, `size -A` on
`slice.cpp.obj` gives 265 bytes of `.rodata`, and the map gives it 2,082: the rest are LVGL's strings, merged into the
pool that the map lists under the slice. Use `size -A` on the object for its own strings.

`symdiff.py` on the slice before and after the one-line change `dial.set({.value = v})` to `dial.set<"value">(v)`
(the variant `set-setone` of the research note, measured 2026-11-28):

```text
added 0 symbols, 0 bytes
removed 262 symbols, 15222 bytes
resized 6 symbols, -698 bytes
 -    6298 W _ZN2lv6detail15apply_set_propsIXtlNS0_5fixedILj4EEEtlA4_cLc97ELc114ELc99EEEEvEEvP9_lv_obj_tRKNS0_12s
 -    2788 W _ZN2lv6detail17apply_style_localINS0_8style_ofIvE4typeEvEEvP9_lv_obj_tRKT_m
 -     100 T lv_arc_set_mode
```

`closure.py` on the before build, with `objdump -d` and `objdump -s -j .text -j .data` of the ELF:

```text
roots: 1; reachable only through them: 255 symbols, 15088 bytes
    6300 _ZN2lv6detail15apply_set_propsIXtlNS0_5fixedILj4EEEtlA4_cLc97ELc114ELc99EEEEvEEvP9_lv_obj_tRKNS0_12s
    2788 _ZN2lv6detail17apply_style_localINS0_8style_ofIvE4typeEvEEvP9_lv_obj_tRKT_m
     100 lv_arc_set_mode
```

All 255 symbols are gone from the A/B build, and 7 of the 262 removed symbols were not predicted. Without `--words` the
script reports 247 symbols and 17,272 bytes, a set that includes functions the A/B build still links. The A/B build
removed 34,024 bytes of flash in all; the other bytes were contract records and their strings, which no call graph sees.

`sizegate.py` with the budget `{"warn": 256, "block": 1024, "baseline": {"slice.elf": {"flash": 247000, "ram": 73208}},
"gap": {"a": "slice.elf", "b": "slice_c.elf", "max": 3040}}`, on the `size` output of the after and the before build:

```text
ok    slice.elf flash: 247000 (+0 against 247000)
ok    slice.elf ram: 73208 (+0 against 73208)
ok    gap slice.elf - slice_c.elf: +2528 flash (max +3040)

BLOCK slice.elf flash: 283724 (+36724 against 247000)
BLOCK slice.elf ram: 77240 (+4032 against 73208)
BLOCK gap slice.elf - slice_c.elf: +39252 flash (max +3040)
```

lvgl26 has no size gate today. Section 8 of its research note
([docs/research/size-vs-c.md at 3a23a478](https://github.com/filipsajdak/lvgl26/blob/3a23a478ca2593d4d6517e8d7854f6a4ae72cb15/docs/research/size-vs-c.md))
proposes one with these limits.

## Limits

- An object file shows what the compiler emitted; the linker may drop some of it (`--gc-sections`) or merge it. Read the
  map or the ELF for what ships.
- `closure.py` is an estimate. Words that look like addresses add edges, and pointers it cannot see remove them. Build the
  program without the function to measure the saving.
- `mapagg.py` attributes a merged string pool to one object, as the map does.
- The scripts were run on GNU binutils 2.47 output for arm-none-eabi. Another target's `objdump` prints branches
  differently, and `closure.py` reads only the ARM and Thumb branch mnemonics.

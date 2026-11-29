# lvgl26 on Cortex-M4: before and after the size fixes

The measurements behind the wro.cpp posts of December 2026 on lvgl26's size: "What a C++26 contract check costs on a
microcontroller" (13 Dec, rows 1 and 5), the options-struct post (16 Dec) and "Where did my flash go?" (20 Dec, rows 1-6).
lvgl26 is written by Filip Sajdak, who runs wro.cpp.

- BEFORE: lvgl26 at [`03496b8`](https://github.com/filipsajdak/lvgl26/commit/03496b880bf0f15f560741aa0aa90e9f4fd52132) (branch `feat/arm-c-baseline`, PR [#279](https://github.com/filipsajdak/lvgl26/pull/279)).
- AFTER: lvgl26 at [`3a23a478`](https://github.com/filipsajdak/lvgl26/commit/3a23a478ca2593d4d6517e8d7854f6a4ae72cb15) (main, 2026-11-29). It contains [#302](https://github.com/filipsajdak/lvgl26/pull/302) 38d1761, [#303](https://github.com/filipsajdak/lvgl26/pull/303) 596fcc9, [#304](https://github.com/filipsajdak/lvgl26/pull/304) feb91a3, [#305](https://github.com/filipsajdak/lvgl26/pull/305) 5faa568, [#306](https://github.com/filipsajdak/lvgl26/pull/306) fcd7e7b and [#307](https://github.com/filipsajdak/lvgl26/pull/307) 2299e9f; each was checked with `git merge-base --is-ancestor`.

Setup shared by both states:
- The `arm-m4` preset of lvgl26 (`MinSizeRel`, `-Os`), arm-none-eabi GCC 16.2.0, LVGL v9.6.0 in the default configuration.
- `tools/arm-run.sh` of lvgl26 builds and runs the slice; the variants below are configured the same way.
- QEMU `mps2-an386`, run with `-cpu cortex-m4 -semihosting-config enable=on,target=native`.
- The sysroot is the one that lvgl26's `tools/arm-toolchain.sh` installs, passed as `LVGL26_ARM_SYSROOT`.
- LVGL comes from a local copy of the v9.6.0 source, passed with `-DFETCHCONTENT_SOURCE_DIR_LVGL` (no download).

How to read the tables:
- Flash = text + data. RAM = data + bss.
- Heap is what each program prints: LVGL's heap taken by the screen and by the task, after the display exists.
- Every run printed `ok` in both programs.
- The source column names the build variant. The build directories (logs, ELFs, maps, program output, `size`) are local
  and not published; the variants are described in "Commands".

## Measured vs carried over

- **AFTER rows:** all measured on 2026-11-29. Row 1 is also measured by `tools/arm-run.sh` itself, and matches variant `ship`.
- **BEFORE rows:** measured on 2026-11-28 and carried over. The BEFORE base was built again on 2026-11-29 with the LVGL copy used here and gave identical numbers: 279,500 / 4,224 / 73,016, and C 244,288 / 184 / 73,020.
- **Plain C:** the C program and its build did not change between the two states. Its AFTER numbers equal its BEFORE numbers in every row.

## 1. The slice as the repository ships it, and plain C

| | text | data | bss | flash | heap screen / task | source |
|---|---|---|---|---|---|---|
| lvgl26 BEFORE | 279,500 | 4,224 | 73,016 | 283,724 | 988 / 128 | BEFORE `base` |
| lvgl26 AFTER | 246,808 | 192 | 73,016 | 247,000 | 988 / 128 | AFTER `ship`, and `tools/arm-run.sh` |
| plain C | 244,288 | 184 | 73,020 | 244,472 | 964 / 36 | both |
| **gap to C, BEFORE → AFTER** | | | | **+39,252 → +2,528** | | |

- lvgl26 lost 36,724 bytes of flash and 4,032 bytes of RAM (data).
- AFTER, the preset compiles contracts as `quick_enforce` and links `-Wl,--defsym=_ZSt9terminatev=abort`, and the slice uses `dial.set<"value">(...)`.
- `arm-run.sh` also passed its violation check: "a violated precondition stops the program".

## 2. Full LTO on both programs

The preset has no LTO option. The manual recipe adds these to the preset:
- `-DCMAKE_CXX_FLAGS_MINSIZEREL="-Os -DNDEBUG -flto"` and `-DCMAKE_C_FLAGS_MINSIZEREL="-Os -DNDEBUG -flto"`
- `-DCMAKE_EXE_LINKER_FLAGS_MINSIZEREL="-flto -Os"`
- `-DCMAKE_AR=arm-none-eabi-gcc-ar` and `-DCMAKE_RANLIB=arm-none-eabi-gcc-ranlib`

| | text | data | bss | flash | heap | source |
|---|---|---|---|---|---|---|
| lvgl26 BEFORE: LTO of LVGL only; `-flto` on slice.cpp was a GCC 16.2 ICE | 268,548 | 4,144 | 73,016 | 272,692 | 988 / 128 | BEFORE `lto-c`; the ICE is GCC bug 123970 |
| lvgl26 AFTER: full LTO | 234,620 | 112 | 73,016 | 234,732 | 988 / 128 | AFTER `lto` |
| plain C, full LTO | 232,324 | 104 | 73,020 | 232,428 | 964 / 36 | both |
| **gap to C** | | | | **+40,264 → +2,304 (0.99 %)** | | |

## 3. One more label and arc pair: the slope

Each extra pair is `lv::label({.text = "Item i"})` plus `lv::arc({.range = {0, 240}, .size = {40 * px, 40 * px}, .value = i})`. The C program makes the same widgets with the same calls. A generator writes the N pairs into `examples/mcu/slice.cpp` and `tools/arm_slice_c.c`; the variant `nN-s0-local` has N pairs.

| | flash N = 0 / 4 / 16 | flash per pair (4 → 16) | heap screen N = 0 / 4 / 16 | heap per pair |
|---|---|---|---|---|
| lvgl26 BEFORE | 283,724 / 285,096 / 287,356 | 188.3 | 988 / 2,804 / 8,244 | 453.3 |
| lvgl26 AFTER | 247,000 / 247,312 / 248,132 | **68.3** | 988 / 2,804 / 8,244 | 453.3 |
| plain C | 244,472 / 244,692 / 245,380 | 57.3 | 964 / 2,816 / 8,436 | 468.3 |

- Sources: BEFORE `base`, `n4-s0-local`, `n16-s0-local`; AFTER `ship`, `n4-s0-local`, `n16-s0-local`.
- The C task heap prints 48 at N = 4 and 16 (36 at N = 0), the same in both states.

## 4. Styled pair, N = 16

Every widget gets four style properties: bg colour, padding, radius, text colour. lvgl26 uses one constant `lv::style`. C uses either `lv_obj_set_style_*` (local styles) or one shared `lv_style_t`. Variants `n16-s1-local` and `n16-s1-shared`.

| | text | data | bss | flash | heap screen / task | source |
|---|---|---|---|---|---|---|
| lvgl26 BEFORE | 283,568 | 4,296 | 73,016 | 287,864 | 8,636 / 128 | BEFORE `n16-s1-local` |
| lvgl26 AFTER | 248,512 | 192 | 73,016 | 248,704 | 8,636 / 128 | AFTER `n16-s1-local` |
| C, local styles | 246,900 | 184 | 73,020 | 247,084 | 10,140 / 36 | both |
| C, one shared style | 245,684 | 184 | 73,032 | 245,868 | 8,836 / 48 | BEFORE and AFTER `n16-s1-shared` |

- AFTER, lvgl26 is +1,620 flash over C with local styles and uses 1,504 bytes (15 %) less heap.
- Against C with one shared style it is +2,836 flash and uses 200 bytes less heap.

## 5. Contracts: the preset's semantic against `ignore`

| | text | data | bss | flash | source |
|---|---|---|---|---|---|
| BEFORE, `enforce` (default then) | 279,500 | 4,224 | 73,016 | 283,724 | BEFORE `base` |
| BEFORE, `ignore` | 260,748 | 192 | 73,016 | 260,940 | BEFORE `c-ignore` |
| **BEFORE cost of the checks** | | **4,032** | 0 | **22,784** | |
| AFTER, `quick_enforce` (preset) | 246,808 | 192 | 73,016 | 247,000 | AFTER `ship` |
| AFTER, `ignore` | 246,444 | 192 | 73,016 | 246,636 | AFTER `ignore` |
| **AFTER cost of the checks** | | **0** | 0 | **364** | |

- The `ignore` builds add `-DCMAKE_CXX_FLAGS_MINSIZEREL="-Os -DNDEBUG -fcontract-evaluation-semantic=ignore"`, which comes after the preset's `quick_enforce` on the command line.
- AFTER, a violated `pre` stops the program (arm-run.sh's violation check), and no `__cxa_throw`, `__cxa_allocate_exception` or `__gxx_personality` is in the ELF.

## 6. Absolute paths in the firmware

`strings slice.elf | grep -c "$HOME"` (the build machine's home directory):

| | count | source |
|---|---|---|
| BEFORE | 8 | BEFORE `base` |
| AFTER, the preset (arm-run.sh) | **0** | `tools/arm-run.sh` |
| AFTER, variants `ship` and `lto` | **0** | |

## Commands

From a clone of lvgl26, with the sysroot of `tools/arm-toolchain.sh` and a local LVGL v9.6.0 source in `build/_lvgl-src`:

```sh
export LVGL26_ARM_SYSROOT=<sysroot from tools/arm-toolchain.sh>
git checkout --detach 3a23a478
tools/arm-run.sh -DFETCHCONTENT_SOURCE_DIR_LVGL=$PWD/build/_lvgl-src    # row 1, row 6
# Each variant: configure as the preset arm-m4 does, plus the variant's -D options, then build and run
cmake -S . -B build/final-<name> -G Ninja -DCMAKE_TOOLCHAIN_FILE=cmake/arm/toolchain.cmake \
  -DCMAKE_BUILD_TYPE=MinSizeRel -DLVGL26_LVGL_REF=v9.6.0 -DLVGL26_BUILD_TESTS=OFF \
  -DLVGL26_BUILD_MCU_EXAMPLE=ON -DFETCHCONTENT_SOURCE_DIR_LVGL=$PWD/build/_lvgl-src <extra -D...>
cmake --build build/final-<name> -j 6 --target slice.elf slice_c.elf
qemu-system-arm -M mps2-an386 -cpu cortex-m4 -nographic \
  -semihosting-config enable=on,target=native -kernel build/final-<name>/examples/mcu/slice.elf
arm-none-eabi-size build/final-<name>/examples/mcu/slice.elf
```

The variants:

| variant | change |
|---|---|
| `base` (BEFORE), `ship` (AFTER) | none: the repository as it is at that commit |
| `ignore` (AFTER), `c-ignore` (BEFORE) | `-DCMAKE_CXX_FLAGS_MINSIZEREL="-Os -DNDEBUG -fcontract-evaluation-semantic=ignore"` |
| `lto` (AFTER) | the four LTO options of row 2 |
| `lto-c` (BEFORE) | the same, with `-flto` on the C sources only |
| `nN-s0-local` | N more label and arc pairs in both programs (row 3) |
| `n16-s1-local`, `n16-s1-shared` | 16 pairs, four style properties on every widget; C with local styles or one shared `lv_style_t` (row 4) |

The slope and styled variants write into `examples/mcu/slice.cpp` and `tools/arm_slice_c.c`, are built, and are put back with `git checkout --`.

# LVGL 9.6.1: the read past a memory-mapped file

LVGL 9.6.1 (16 December 2026) fixes four security advisories. This directory reduces one of them,
[GHSA-j4m6-rm4m-6j95](https://github.com/lvgl/lvgl/security/advisories/GHSA-j4m6-rm4m-6j95), to the
length arithmetic of `lv_fs_read_cached()`. It is a model, not LVGL code, and it needs no input file.
The fix in LVGL is [commit cd75ce0c46](https://github.com/lvgl/lvgl/commit/cd75ce0c46).

For a file that is a block of memory, the old code computed `remaining` as the bytes left plus one.
It clamped a request only when `wanted > remaining`, so a request for exactly `remaining` bytes
passed. The fix writes `>=`.

## Run it

```sh
g++ -std=c++26 -O1 -g -fsanitize=address examples/memfs_read_past_end.cpp -o model
./model        # fixed condition, exit 0
./model old    # old condition, AddressSanitizer stops it, exit 1
```

## Observed, 2026-12-24, Compiler Explorer, x86-64 GCC 16.2 (`g162`)

Options: `-std=c++26 -O1 -g -fsanitize=address`.

With no argument, exit 0:

```text
asked for 6 at offset 6, copied 4
asked for 5 at offset 6, copied 4
asked for 4 at offset 6, copied 4
```

With `old`, exit 1. The first request is clamped, the second is not (addresses left out):

```text
asked for 6 at offset 6, copied 4
ERROR: AddressSanitizer: heap-buffer-overflow
READ of size 5
    #0 in memcpy
is located 0 bytes after 10-byte region
```

The default program also builds and exits 0 with `-std=c++26 -Wall -Wextra -Werror -O2`.

- Fixed condition: https://godbolt.org/z/hrq46KoGT
- Old condition (argument `old`): https://godbolt.org/z/rdne631KG

## Not run

LVGL itself, other compilers, MSVC, macOS and Arm.

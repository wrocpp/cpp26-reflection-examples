#!/usr/bin/env python3
"""Compare the symbols of two builds: what was added, what was removed, what changed size.

Usage:
    symdiff.py before.nm after.nm [--top N]
    symdiff.py before.elf after.elf --nm arm-none-eabi-nm [--top N]

The .nm inputs are the output of `nm -S` (address, size, type, name). With --nm the script runs
that nm on two ELF files itself. Symbols without a size (labels, $t and $d mapping symbols) are
ignored. Names are compared as nm prints them, so use the same demangling on both sides.
"""

import argparse
import subprocess
import sys

DEFAULT_TOP = 12
NAME_WIDTH = 100
FIELDS_WITH_SIZE = 4  # address, size, type, name


def parse_nm(text):
    """Map name -> (size, type) from `nm -S` output. A demangled name may contain spaces."""
    symbols = {}
    for line in text.splitlines():
        fields = line.split(maxsplit=FIELDS_WITH_SIZE - 1)
        if len(fields) < FIELDS_WITH_SIZE:
            continue
        _, size, kind, name = fields
        if name.startswith("$"):
            continue
        symbols[name] = (int(size, 16), kind)
    return symbols


def read_symbols(path, nm_tool):
    if nm_tool:
        result = subprocess.run([nm_tool, "-S", path], capture_output=True, text=True, check=True)
        return parse_nm(result.stdout)
    with open(path, encoding="utf-8", errors="replace") as file:
        return parse_nm(file.read())


def compare(before, after):
    """(added, removed, resized): added and removed map name -> (size, type); resized name -> (old, new)."""
    added = {name: value for name, value in after.items() if name not in before}
    removed = {name: value for name, value in before.items() if name not in after}
    resized = {
        name: (before[name][0], after[name][0])
        for name in before.keys() & after.keys()
        if before[name][0] != after[name][0]
    }
    return added, removed, resized


def report(added, removed, resized, top):
    growth = sum(new - old for old, new in resized.values())
    lines = [
        f"added {len(added)} symbols, {sum(size for size, _ in added.values())} bytes",
        f"removed {len(removed)} symbols, {sum(size for size, _ in removed.values())} bytes",
        f"resized {len(resized)} symbols, {growth:+} bytes",
    ]
    by_size = lambda item: (-item[1][0], item[0])
    lines += [f" + {size:7} {kind} {name[:NAME_WIDTH]}" for name, (size, kind) in sorted(added.items(), key=by_size)[:top]]
    lines += [f" - {size:7} {kind} {name[:NAME_WIDTH]}" for name, (size, kind) in sorted(removed.items(), key=by_size)[:top]]
    by_change = lambda item: (-abs(item[1][1] - item[1][0]), item[0])
    lines += [f" ~ {new - old:+7}   {name[:NAME_WIDTH]}" for name, (old, new) in sorted(resized.items(), key=by_change)[:top]]
    return lines


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("before")
    parser.add_argument("after")
    parser.add_argument("--nm", help="run this nm on two ELF files instead of reading nm -S listings")
    parser.add_argument("--top", type=int, default=DEFAULT_TOP, help="rows to list in each group")
    args = parser.parse_args(argv)
    before = read_symbols(args.before, args.nm)
    after = read_symbols(args.after, args.nm)
    print("\n".join(report(*compare(before, after), args.top)))
    return 0


if __name__ == "__main__":
    sys.exit(main())

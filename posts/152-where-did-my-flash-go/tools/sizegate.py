#!/usr/bin/env python3
"""Fail a build whose flash or RAM grew past a budget in bytes.

Usage:
    sizegate.py budget.json sizes.txt
    sizegate.py budget.json a.elf b.elf --size arm-none-eabi-size

sizes.txt is the output of `size` in its default (Berkeley) format: text data bss dec hex filename.
With --size the script runs that tool on the ELF files itself. budget.json:

    {
      "warn": 256, "block": 1024,
      "baseline": {"slice.elf": {"flash": 247000, "ram": 73208}},
      "gap": {"a": "slice.elf", "b": "slice_c.elf", "max": 3040}
    }

Flash is text + data, RAM is data + bss. A file is matched by its base name. Growth above "warn"
bytes prints WARN; above "block" bytes prints BLOCK and the exit status is 1. "gap" is optional:
it blocks when flash(a) - flash(b) exceeds "max", which keeps a change in a shared library out of
your own account. Limits are in bytes, not percent: size is deterministic, and 0.25 % of 250 KB
is 625 bytes, more than most changes that deserve a look.
"""

import argparse
import json
import subprocess
import sys

BERKELEY_FIELDS = 6  # text data bss dec hex filename
EXIT_OK = 0
EXIT_BLOCKED = 1


def parse_size(text):
    """Map base name -> {"flash", "ram"} from Berkeley `size` output."""
    found = {}
    for line in text.splitlines():
        fields = line.split(maxsplit=BERKELEY_FIELDS - 1)
        if len(fields) < BERKELEY_FIELDS or not fields[0].isdigit():
            continue
        text_bytes, data, bss = (int(field) for field in fields[:3])
        name = fields[5].strip().rsplit("/", 1)[-1]
        found[name] = {"flash": text_bytes + data, "ram": data + bss}
    return found


def verdict(growth, warn, block):
    if growth > block:
        return "BLOCK"
    if growth > warn:
        return "WARN"
    return "ok"


def check_baseline(measured, budget):
    """Rows of (verdict, message) for every file and quantity in the baseline."""
    rows = []
    for name, limits in sorted(budget.get("baseline", {}).items()):
        if name not in measured:
            rows.append(("BLOCK", f"{name}: not measured"))
            continue
        for quantity, base in sorted(limits.items()):
            now = measured[name][quantity]
            growth = now - base
            rows.append((verdict(growth, budget["warn"], budget["block"]),
                         f"{name} {quantity}: {now} ({growth:+} against {base})"))
    return rows


def check_gap(measured, gap):
    if gap is None:
        return []
    if gap["a"] not in measured or gap["b"] not in measured:
        return [("BLOCK", f"gap: {gap['a']} or {gap['b']} not measured")]
    difference = measured[gap["a"]]["flash"] - measured[gap["b"]]["flash"]
    state = "BLOCK" if difference > gap["max"] else "ok"
    return [(state, f"gap {gap['a']} - {gap['b']}: {difference:+} flash (max {gap['max']:+})")]


def measure(paths, size_tool):
    if size_tool:
        return parse_size(subprocess.run([size_tool, *paths], capture_output=True, text=True, check=True).stdout)
    measured = {}
    for path in paths:
        with open(path, encoding="utf-8") as file:
            measured.update(parse_size(file.read()))
    return measured


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("budget", help="JSON file with warn, block, baseline and an optional gap")
    parser.add_argument("inputs", nargs="+", help="size output files, or ELF files with --size")
    parser.add_argument("--size", help="run this size tool on the inputs")
    args = parser.parse_args(argv)
    with open(args.budget, encoding="utf-8") as file:
        budget = json.load(file)
    measured = measure(args.inputs, args.size)
    rows = check_baseline(measured, budget) + check_gap(measured, budget.get("gap"))
    for state, message in rows:
        print(f"{state:5} {message}")
    return EXIT_BLOCKED if any(state == "BLOCK" for state, _ in rows) else EXIT_OK


if __name__ == "__main__":
    sys.exit(main())

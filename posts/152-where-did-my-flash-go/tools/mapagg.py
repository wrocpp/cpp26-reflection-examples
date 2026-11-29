#!/usr/bin/env python3
"""Sum a GNU ld link map by where the bytes come from and what kind of section holds them.

Usage:
    mapagg.py A.map                 one table: source, kind, bytes
    mapagg.py A.map B.map           two columns and their difference, largest difference first
    mapagg.py A.map B.map --json out.json   also write every (source, kind) pair as JSON

A source is the object file (app.cpp.obj) or the archive (liblvgl.a). With --members, an archive
member is its own source (liblvgl.a(lv_obj.c.obj)). A kind is text, rodata, data or bss, the four
that take flash or RAM; every other allocated section is "other:<name>". Sections that are not
loaded (debug info, .comment, .ARM.attributes) are skipped.

Flash is text + rodata + data. RAM is data + bss.

The linker merges string sections (.rodata.str1.1) across objects and the map lists the merged pool
under the first object that contributes to it, so that object's rodata includes other objects'
strings. Run `size -A` on the object for its own.
"""

import argparse
import collections
import json
import re
import sys

MAP_START = "Linker script and memory map"
# An input section on one line:  " .text.foo   0x00000100   0x2c path/to/file.o"
ONE_LINE = re.compile(r"^ (\.\S+|COMMON)\s+0x([0-9a-fA-F]+)\s+0x([0-9a-fA-F]+)\s+(\S.*)$")
# A long input-section name gets its own line, and the address, size and file follow on the next.
NAME_ONLY = re.compile(r"^ (\.\S+|COMMON)$")
CONTINUATION = re.compile(r"^\s+0x([0-9a-fA-F]+)\s+0x([0-9a-fA-F]+)\s+(\S.*)$")
ARCHIVE_MEMBER = re.compile(r"^(.*?)([^/]+\.a)\((.+)\)$")
NOT_LOADED = (".debug", ".comment", ".ARM.attributes", ".stab", ".note.gnu")
KIND_PREFIXES = (
    (".text", "text"),
    (".rodata", "rodata"),
    (".data", "data"),
    (".bss", "bss"),
    ("COMMON", "bss"),
)


def kind_of(section):
    """text, rodata, data, bss, or other:<section>; None for a section that is not loaded."""
    if section.startswith(NOT_LOADED):
        return None
    for prefix, kind in KIND_PREFIXES:
        if section == prefix or section.startswith(prefix + "."):
            return kind
    return "other:" + section


def source_of(path, members):
    """The archive (or archive member) or the object file name, without directories."""
    found = ARCHIVE_MEMBER.match(path.strip())
    if found is None:
        return path.strip().rsplit("/", 1)[-1]
    archive, member = found.group(2), found.group(3)
    return f"{archive}({member})" if members else archive


def input_sections(lines):
    """Yield (section, size, path) for every input section after the memory map starts."""
    pending = None
    for line in lines:
        name_only = NAME_ONLY.match(line)
        if name_only:
            pending = name_only.group(1)
            continue
        one_line = ONE_LINE.match(line)
        if one_line:
            pending = None
            yield one_line.group(1), int(one_line.group(3), 16), one_line.group(4)
            continue
        continued = CONTINUATION.match(line)
        if continued and pending is not None:
            yield pending, int(continued.group(2), 16), continued.group(3)
        pending = None


def aggregate(text, members=False):
    """Counter of (source, kind) -> bytes for one map file's text."""
    lines = text.splitlines()
    try:
        start = lines.index(MAP_START)
    except ValueError:
        raise SystemExit(f"not a GNU ld map: no line '{MAP_START}'")
    totals = collections.Counter()
    for section, size, path in input_sections(lines[start:]):
        kind = kind_of(section)
        if kind is not None and size:
            totals[(source_of(path, members), kind)] += size
    return totals


def table_one(totals):
    rows = sorted(totals.items(), key=lambda item: -item[1])
    out = [f"{'source':44} {'kind':16} {'bytes':>9}"]
    out += [f"{source[:44]:44} {kind[:16]:16} {size:9}" for (source, kind), size in rows]
    return out


def table_two(first, second):
    keys = sorted(set(first) | set(second), key=lambda key: (-abs(first[key] - second[key]), key))
    out = [f"{'source':44} {'kind':16} {'A':>9} {'B':>9} {'B - A':>9}"]
    for source, kind in keys:
        a, b = first[(source, kind)], second[(source, kind)]
        out.append(f"{source[:44]:44} {kind[:16]:16} {a:9} {b:9} {b - a:+9}")
    return out


def as_json(*counters):
    return [{f"{source}|{kind}": size for (source, kind), size in counter.items()} for counter in counters]


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("maps", nargs="+", help="one or two GNU ld map files")
    parser.add_argument("--members", action="store_true", help="split archives into their members")
    parser.add_argument("--json", help="write the totals as JSON to this file")
    args = parser.parse_args(argv)
    if len(args.maps) > 2:
        parser.error("give one or two map files")
    totals = []
    for path in args.maps:
        with open(path, encoding="utf-8", errors="replace") as file:
            totals.append(aggregate(file.read(), args.members))
    lines = table_one(totals[0]) if len(totals) == 1 else table_two(*totals)
    print("\n".join(lines))
    if args.json:
        with open(args.json, "w", encoding="utf-8") as file:
            json.dump(as_json(*totals), file, indent=1, sort_keys=True)
    return 0


if __name__ == "__main__":
    sys.exit(main())

#!/usr/bin/env python3
"""Estimate the code that is reachable only through some functions: what removing them could save.

Usage:
    closure.py program.dis --root NAME [--root NAME ...] [--words program.hex]
               [--entry NAME ...] [--match] [--top N] [--full]

program.dis is `objdump -d` of the linked ELF (not demangled, so the names match nm).
program.hex is `objdump -s -j .text -j .data` of the same ELF (the sections that hold pointers).

The script builds a graph of the symbols in the disassembly:
  - a branch (bl, b, blx, a conditional b) to <symbol> is an edge;
  - with --words, every 32-bit word that equals the start of a symbol is an edge from the symbol
    that holds the word: a function pointer in a literal pool, a class table in .rodata. A word that
    no symbol in the disassembly holds (a pointer in .data) makes its target an entry.
It then computes

    reachable from the entries                     (default entries: main, reset, Reset_Handler)
    reachable from the entries with the roots cut

and prints the difference: the code that only the roots keep alive. A NAME matches a symbol
exactly or, with --match, every symbol that contains it. A size is the distance to the next
symbol, so it includes the literal pool.

This is an estimate. Without --words, a function also reached through a pointer looks as if only
the roots keep it, so the count is too high. With --words, a word that only looks like an address
adds an edge, which can make the count too low. Build the program without the roots to measure
the saving; symdiff.py compares the two builds.
"""

import argparse
import bisect
import re
import sys

DEFAULT_ENTRIES = ("main", "reset", "Reset_Handler")
DEFAULT_TOP = 15
THUMB_BIT = 1
NAME_WIDTH = 100
WORD_BYTES = 4
HEX_DIGITS_PER_WORD = 2 * WORD_BYTES
SYMBOL = re.compile(r"^([0-9a-f]+) <(.+)>:$")
BRANCH = re.compile(r"\s(?:bl|blx|b|b\.[nw]|b[a-z]{2}(?:\.[nw])?)\s+[0-9a-f]+ <([^>+]+)(?:\+0x[0-9a-f]+)?>")
HEX_LINE = re.compile(r"^ ([0-9a-f]+) ((?:[0-9a-f]{2,8} ?){1,4})")


def parse_disassembly(text):
    """(starts, branches): symbol -> start address, symbol -> names it branches to."""
    starts, branches, current = {}, {}, None
    for line in text.splitlines():
        header = SYMBOL.match(line)
        if header:
            current = header.group(2)
            starts.setdefault(current, int(header.group(1), 16))
            branches.setdefault(current, set())
        elif current is not None:
            branches[current].update(BRANCH.findall(line))
    return starts, branches


def parse_words(text):
    """(address, value) for each aligned 32-bit little-endian word of an `objdump -s` dump."""
    words = []
    for line in text.splitlines():
        found = HEX_LINE.match(line)
        if not found:
            continue
        address = int(found.group(1), 16)
        for group in found.group(2).split():
            if len(group) == HEX_DIGITS_PER_WORD:
                words.append((address, int.from_bytes(bytes.fromhex(group), "little") & ~THUMB_BIT))
            address += len(group) // 2
    return words


class Layout:
    """The symbols in address order: which one starts at an address, which one holds it, how big."""

    def __init__(self, starts):
        self.names = sorted(starts, key=lambda name: starts[name])
        self.addresses = [starts[name] for name in self.names]
        self.at = {address: name for name, address in starts.items()}

    def holder(self, address):
        """The symbol whose range holds the address; the last symbol's range is empty."""
        index = bisect.bisect_right(self.addresses, address) - 1
        if index < 0 or index + 1 >= len(self.names):
            return None
        return self.names[index]

    def sizes(self):
        ends = self.addresses[1:] + self.addresses[-1:]
        return {name: end - start for name, start, end in zip(self.names, self.addresses, ends)}


def build_graph(starts, branches, words):
    """(graph, extra_entries): symbol -> symbols it references, and the targets of unowned words."""
    graph = {name: {target for target in targets if target in starts and target != name}
             for name, targets in branches.items()}
    layout, extra = Layout(starts), set()
    for address, value in words:
        target = layout.at.get(value)
        if target is None:
            continue
        holder = layout.holder(address)
        if holder is None:
            extra.add(target)
        elif holder != target:
            graph[holder].add(target)
    return graph, extra


def reachable(graph, entries, cut=frozenset()):
    seen, stack = set(), [entry for entry in entries if entry in graph and entry not in cut]
    while stack:
        name = stack.pop()
        if name not in seen:
            seen.add(name)
            stack.extend(callee for callee in graph[name] if callee not in cut and callee not in seen)
    return seen


def select(names, patterns, by_substring):
    if by_substring:
        return {name for name in names for pattern in patterns if pattern in name}
    return {name for name in names if name in patterns}


def only_through(graph, entries, roots):
    """The symbols that the entries reach, but no longer reach once the roots are cut."""
    return reachable(graph, entries) - reachable(graph, entries, frozenset(roots))


def read(path):
    with open(path, encoding="utf-8", errors="replace") as file:
        return file.read()


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("disassembly", help="objdump -d output of the linked ELF")
    parser.add_argument("--root", action="append", required=True, help="symbol to cut (repeat)")
    parser.add_argument("--words", help="objdump -s output of the sections that hold pointers")
    parser.add_argument("--entry", action="append", help="entry point (repeat); default main, reset")
    parser.add_argument("--match", action="store_true", help="a root matches every symbol containing it")
    parser.add_argument("--top", type=int, default=DEFAULT_TOP, help="largest symbols to list")
    parser.add_argument("--full", action="store_true", help="print names in full")
    args = parser.parse_args(argv)
    starts, branches = parse_disassembly(read(args.disassembly))
    graph, extra = build_graph(starts, branches, parse_words(read(args.words)) if args.words else [])
    roots = select(starts, args.root, args.match)
    if not roots:
        raise SystemExit("no symbol matches the roots")
    kept = only_through(graph, set(args.entry or DEFAULT_ENTRIES) | (extra - roots), roots)
    size_of = Layout(starts).sizes()
    width = None if args.full else NAME_WIDTH
    print(f"roots: {len(roots)}; reachable only through them: {len(kept)} symbols, "
          f"{sum(size_of[name] for name in kept)} bytes")
    for name in sorted(kept, key=lambda name: (-size_of[name], name))[: args.top]:
        print(f" {size_of[name]:7} {name[:width]}")
    return 0


if __name__ == "__main__":
    sys.exit(main())

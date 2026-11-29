"""Run the four tools on the committed sample firmware and check what each one reports.

Run from anywhere, without an ARM toolchain:
    python3 -I -m unittest discover -s posts/152-where-did-my-flash-go/tests -v
"""

import json
import pathlib
import subprocess
import sys
import tempfile
import unittest

HERE = pathlib.Path(__file__).resolve().parent.parent
TOOLS = HERE / "tools"
SAMPLE = HERE / "sample"
APPLY = "_ZN6sample5applyERNS_6widgetERKNS_7optionsE"
SET_HIDDEN = "_ZN6sample10set_hiddenERNS_6widgetEb"
SET_VALUE = "_ZN6sample9set_valueERNS_6widgetEi"
EXIT_BLOCKED = 1

# What the sample firmware measures (sample/before.size and sample/after.size).
BEFORE_FLASH = 356 + 36
AFTER_FLASH = 126 + 36
AFTER_RAM = 36 + 0
# Bytes that leave the program between the two builds (sample/*.nm): apply, four setters, the options.
REMOVED_SYMBOLS = 6
REMOVED_BYTES = 226
# What the call graph says only apply keeps alive, with the words of .text and .data read.
ONLY_THROUGH_APPLY = 6
ONLY_THROUGH_APPLY_BYTES = 192
# The library's code before and after (sample/*.map).
LIBRARY_TEXT_BEFORE = 196
LIBRARY_TEXT_AFTER = 22


def run(tool, *args, check=True):
    result = subprocess.run([sys.executable, "-I", str(TOOLS / tool), *map(str, args)],
                            capture_output=True, text=True)
    if check and result.returncode != 0:
        raise AssertionError(f"{tool} exited {result.returncode}: {result.stderr}")
    return result


class MapAggregation(unittest.TestCase):
    def test_library_code_drops_when_apply_goes(self):
        out = run("mapagg.py", SAMPLE / "before.map", SAMPLE / "after.map").stdout
        row = next(line for line in out.splitlines() if line.startswith("libwidget.a") and " text " in line)
        self.assertEqual(row.split()[-3:], [str(LIBRARY_TEXT_BEFORE), str(LIBRARY_TEXT_AFTER),
                                            f"{LIBRARY_TEXT_AFTER - LIBRARY_TEXT_BEFORE:+}"])

    def test_one_map_lists_each_object_and_kind(self):
        out = run("mapagg.py", SAMPLE / "after.map").stdout
        self.assertIn("after.o", out)
        self.assertIn("reset.o", out)
        self.assertNotIn("debug", out)

    def test_members_split_the_archive(self):
        out = run("mapagg.py", SAMPLE / "before.map", "--members").stdout
        self.assertIn("libwidget.a(apply.o)", out)
        self.assertIn("libwidget.a(widget.o)", out)

    def test_json_holds_both_maps(self):
        with tempfile.TemporaryDirectory() as scratch:
            path = pathlib.Path(scratch) / "agg.json"
            run("mapagg.py", SAMPLE / "before.map", SAMPLE / "after.map", "--json", path)
            before, after = json.loads(path.read_text())
        self.assertEqual(before["libwidget.a|text"], LIBRARY_TEXT_BEFORE)
        self.assertEqual(after["libwidget.a|text"], LIBRARY_TEXT_AFTER)

    def test_a_file_that_is_not_a_map_is_refused(self):
        result = run("mapagg.py", SAMPLE / "before.nm", check=False)
        self.assertNotEqual(result.returncode, 0)


class SymbolDiff(unittest.TestCase):
    def test_counts_what_left_the_program(self):
        out = run("symdiff.py", SAMPLE / "before.nm", SAMPLE / "after.nm").stdout.splitlines()
        self.assertEqual(out[0], "added 0 symbols, 0 bytes")
        self.assertEqual(out[1], f"removed {REMOVED_SYMBOLS} symbols, {REMOVED_BYTES} bytes")
        self.assertTrue(any(APPLY in line and line.startswith(" -") for line in out))

    def test_symbols_without_a_size_are_ignored(self):
        out = run("symdiff.py", SAMPLE / "after.nm", SAMPLE / "after.nm").stdout
        self.assertIn("removed 0 symbols, 0 bytes", out)
        self.assertNotIn("bss_end", out)


class Closure(unittest.TestCase):
    def test_with_words_the_pointer_in_data_keeps_set_hidden(self):
        out = run("closure.py", SAMPLE / "before.dis", "--words", SAMPLE / "before.hex", "--root", APPLY).stdout
        self.assertIn(f"reachable only through them: {ONLY_THROUGH_APPLY} symbols, "
                      f"{ONLY_THROUGH_APPLY_BYTES} bytes", out)
        self.assertNotIn(SET_HIDDEN, out)

    def test_without_words_set_hidden_is_counted_too(self):
        out = run("closure.py", SAMPLE / "before.dis", "--root", APPLY).stdout
        self.assertIn(f"reachable only through them: {ONLY_THROUGH_APPLY + 1} symbols", out)
        self.assertIn(SET_HIDDEN, out)

    def test_the_estimate_lists_a_setter_that_the_change_keeps(self):
        # set_value is reached only through apply before the change; the change calls it directly.
        out = run("closure.py", SAMPLE / "before.dis", "--words", SAMPLE / "before.hex", "--root", APPLY).stdout
        self.assertIn(SET_VALUE, out)
        self.assertIn(SET_VALUE, (SAMPLE / "after.nm").read_text())

    def test_match_selects_by_substring(self):
        out = run("closure.py", SAMPLE / "before.dis", "--root", "5apply", "--match").stdout
        self.assertIn("roots: 1;", out)

    def test_an_unknown_root_is_refused(self):
        result = run("closure.py", SAMPLE / "before.dis", "--root", "no_such_symbol", check=False)
        self.assertNotEqual(result.returncode, 0)


class SizeGate(unittest.TestCase):
    def gate(self, budget, size_file=SAMPLE / "after.size"):
        with tempfile.TemporaryDirectory() as scratch:
            path = pathlib.Path(scratch) / "budget.json"
            path.write_text(json.dumps(budget))
            return run("sizegate.py", path, size_file, check=False)

    def test_the_committed_budget_passes(self):
        result = run("sizegate.py", SAMPLE / "budget.json", SAMPLE / "after.size")
        self.assertIn(f"ok    after.elf flash: {AFTER_FLASH} (+0 against {AFTER_FLASH})", result.stdout)

    def test_growth_over_block_fails(self):
        growth = BEFORE_FLASH - AFTER_FLASH
        result = self.gate({"warn": 16, "block": growth - 1,
                            "baseline": {"after.elf": {"flash": AFTER_FLASH - growth, "ram": AFTER_RAM}}})
        self.assertEqual(result.returncode, EXIT_BLOCKED)
        self.assertIn("BLOCK after.elf flash", result.stdout)

    def test_growth_over_warn_only_warns(self):
        result = self.gate({"warn": 0, "block": 64,
                            "baseline": {"after.elf": {"flash": AFTER_FLASH - 1, "ram": AFTER_RAM}}})
        self.assertEqual(result.returncode, 0)
        self.assertIn("WARN  after.elf flash", result.stdout)

    def test_a_missing_file_blocks(self):
        result = self.gate({"warn": 0, "block": 0, "baseline": {"slice.elf": {"flash": 1}}})
        self.assertEqual(result.returncode, EXIT_BLOCKED)

    def test_the_gap_between_two_programs(self):
        with tempfile.TemporaryDirectory() as scratch:
            sizes = pathlib.Path(scratch) / "both.size"
            sizes.write_text((SAMPLE / "before.size").read_text() + (SAMPLE / "after.size").read_text())
            budget = {"warn": 0, "block": 0, "baseline": {},
                      "gap": {"a": "before.elf", "b": "after.elf", "max": BEFORE_FLASH - AFTER_FLASH - 1}}
            result = self.gate(budget, sizes)
        self.assertEqual(result.returncode, EXIT_BLOCKED)
        self.assertIn(f"{BEFORE_FLASH - AFTER_FLASH:+} flash", result.stdout)


if __name__ == "__main__":
    unittest.main()

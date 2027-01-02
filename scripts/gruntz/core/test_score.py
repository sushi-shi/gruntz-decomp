"""A score below 100 never reads as 100."""

import ast
import math
import unittest
from pathlib import Path

from gruntz.core.score import percent


class Shown(unittest.TestCase):
    def test_nothing_below_100_reads_as_100(self):
        for value in (99.995, 99.9954, 99.99999, math.nextafter(100.0, 0.0)):
            self.assertEqual([percent(value, places) for places in (0, 1, 2)],
                             ["99", "99.9", "99.99"])
        self.assertEqual(percent(math.nextafter(100.0, 0.0), 5), "99.99999")

    def test_an_exact_one_does(self):
        self.assertEqual([percent(100.0), percent(100, 5)], ["100.00", "100.00000"])

    def test_decimals_that_are_there_stay(self):
        # 99.73 and 1.15 are a little less as binary numbers.
        for text in ("99.73", "1.15", "57.29", "0.00"):
            self.assertEqual(percent(float(text)), text)

    def test_it_is_rounded_down_everywhere(self):
        self.assertEqual([percent(86.33543), percent(86.33999), percent(0.009)],
                         ["86.33", "86.33", "0.00"])

    def test_no_number(self):
        self.assertEqual(percent(float("nan")), "nan")


#: What a score is called where it is printed.
SCORES = {"pct", "score", "best", "fuzzy", "hist", "hist_max", "bank", "cur", "_pct", "now",
          "without", "score_now", "banked", "most", "top", "peak"}
#: (module, function) that writes a file for programs.
NUMBERS = {("names_in_front/table.py", "write"), ("verify/baseline.py", "render"),
           ("graph/verbs.py", "record_resets"), ("walls/eh_frame.py", "main"),
           ("sibling/verbs.py", "census"), ("verify/eh_data.py", "cells")}


def rounded(path: Path):
    """(function, line) of each f-string that rounds something with such a name."""
    def walk(node, function):
        if isinstance(node, (ast.FunctionDef, ast.AsyncFunctionDef)):
            function = node.name
        if isinstance(node, ast.FormattedValue) and node.format_spec is not None:
            spec = "".join(part.value for part in node.format_spec.values
                           if isinstance(part, ast.Constant))
            inner = node.value.func if isinstance(node.value, ast.Call) else node.value
            if isinstance(inner, ast.Subscript):
                inner = inner.slice
            name = getattr(inner, "id", None) or getattr(inner, "attr", None) \
                or getattr(inner, "value", None)
            if spec.endswith("f") and "+" not in spec and name in SCORES:
                yield function, node.lineno
        for child in ast.iter_child_nodes(node):
            yield from walk(child, function)
    yield from walk(ast.parse(path.read_text()), "")


class Used(unittest.TestCase):
    def test_every_score_that_is_printed_goes_through_it(self):
        package = Path(__file__).resolve().parents[1]
        found = []
        for path in sorted(package.rglob("*.py")):
            module = path.relative_to(package).as_posix()
            if path.name.startswith("test_") or module == "verify/selftest.py":
                continue
            found += [f"{module}:{line}" for function, line in rounded(path)
                      if (module, function) not in NUMBERS]
        self.assertEqual(found, [], "print it with gruntz.core.score.percent")


if __name__ == "__main__":
    unittest.main()

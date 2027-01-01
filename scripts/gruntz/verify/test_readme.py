"""The README's score block counts both sides over the same functions."""

from __future__ import annotations

import unittest

from gruntz.verify import readme as rm
from gruntz.verify import scores


class ScoreWeights(unittest.TestCase):
    def test_a_compiler_helper_is_counted_on_neither_side(self):
        cur = {("a", "f"): 100.0, ("a", "g"): 90.0, ("a", "$E1"): 100.0}
        ledger = {("a", "f"): {"addr": 0x10, "best": 100.0, "hist": 100.0},
                  ("a", "g"): {"addr": 0x20, "best": 95.0, "hist": 100.0},
                  ("a", "$E1"): {"addr": 0x30, "best": 100.0, "hist": 100.0}}
        mods = {"M": {"tf": 3}}
        tot = rm.score_weights(cur, ledger, {("a", "g"): 10}, mods,
                               {"a": "M"}, {0x10, 0x20})
        self.assertEqual((tot["cur"], tot["max"], tot["hist"]), (1, 1, 2))
        self.assertEqual((mods["M"]["mx"], mods["M"]["tf"]), (1, 2))
        self.assertAlmostEqual(mods["M"]["cw"], 50.0)


class Fuzzy(unittest.TestCase):
    def test_functions_exact_at_their_best_make_100_percent(self):
        doc = {"units": [{"name": "x/a", "functions": [
            {"name": "f", "size": "30"}, {"name": "g", "size": "10"}]}]}
        sizes = scores.function_sizes(doc)
        self.assertEqual(sizes, {("a", "f"): 30, ("a", "g"): 10})
        cur = {("a", "f"): 100.0, ("a", "g"): 60.0}
        ledger = {("a", "f"): {"addr": 1, "best": 100.0, "hist": 100.0},
                  ("a", "g"): {"addr": 2, "best": 100.0, "hist": 100.0}}
        mods = {"M": {"tf": 2, "tc": 40, "fzw": 3600.0, "units": 1}}
        tot = rm.score_weights(cur, ledger, sizes, mods, {"a": "M"}, {1, 2})
        # the Model's extents are shorter than the report's: they do not count
        eng = {"real_fn": 2, "real_code": 35, "unmatched_fn": 0,
               "unmatched_code": 0}
        block = rm.render_block(mods, 3600.0, 40, eng, tot)
        self.assertIn("&middot; 100.00% fuzzy.**", block)
        self.assertIn("90.00% / 100.00% / 100.00% fuzzy", block)


if __name__ == "__main__":
    unittest.main()

"""The README's score block counts both sides over the same functions."""

from __future__ import annotations

import unittest

from gruntz.verify import readme as rm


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


if __name__ == "__main__":
    unittest.main()

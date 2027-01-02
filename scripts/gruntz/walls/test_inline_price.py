"""Which cost of a helper gives its callers retail's calls."""

from pathlib import Path
import tempfile
import unittest
from unittest import mock

from gruntz.walls import inline_price
from gruntz.walls.inline_solve import Model
from gruntz.walls.test_inline_solve import flat_root

LEAF = "?leaf300@@YAXXZ"


class Price(unittest.TestCase):
    def setUp(self):
        # 1000 to spend: three of four calls at 300 are expanded.
        self.model = Model.build(flat_root(100, [300, 300, 300, 300]))

    def suits(self, prices, **delta):
        return inline_price.suits(self.model, LEAF, prices, {}, delta.get("delta", {}))

    def test_a_function_with_retails_calls_keeps_its_decisions(self):
        self.assertEqual(self.suits(range(245, 340)), set(range(251, 334)))

    def test_one_call_less_in_retail_needs_a_cheaper_helper(self):
        self.assertEqual(self.suits(range(245, 260), delta={LEAF: -1}), set(range(245, 251)))

    def test_a_trace_of_another_object_is_stale(self):
        with tempfile.TemporaryDirectory() as work:
            built = Path(work) / "unit.obj"
            self.assertTrue(inline_price.stale({"object_sha256": "old"}, built))
            built.write_bytes(b"new")
            with mock.patch("gruntz.walls.inline_trace.object_sha", return_value="new"):
                self.assertTrue(inline_price.stale({"object_sha256": "old"}, built))
                self.assertFalse(inline_price.stale({"object_sha256": "new"}, built))

    def test_neighbouring_costs_with_the_same_functions_are_one_range(self):
        one, none = frozenset({"?f@@YAXXZ"}), frozenset()
        self.assertEqual(inline_price.ranges([1, 2, 3, 5], {1: one, 2: none, 3: none, 5: none}),
                         [(1, 1, one), (2, 3, none), (5, 5, none)])

    def test_a_readable_name_is_one_callee(self):
        names = ["?Push@CPool@@QAEXPAX@Z", "?Pop@CPool@@QAEPAXXZ"]
        self.assertEqual(inline_price.named("CPool::Push", names), names[0])
        self.assertIsNone(inline_price.named("CPool::Peek", names))


if __name__ == "__main__":
    unittest.main()

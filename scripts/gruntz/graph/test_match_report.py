"""What `gruntz match` prints about a unit (no compiler)."""

import unittest

from gruntz.graph.match_report import (Previous, functions, below, judge, trial_lines,
                                       unit_lines)


def row(best, cur=None, hist=None, fp="old", addr=0x1000):
    return {"best": best, "cur": best if cur is None else cur,
            "hist": best if hist is None else hist, "fp": fp, "addr": addr,
            "tries": 1, "state": ""}


class Judge(unittest.TestCase):
    def test_an_unedited_dip_keeps_max_and_is_no_change(self):
        self.assertEqual(judge(60.0, row(100.0), False), ("", True))
        self.assertEqual(judge(99.0, row(98.0), False), ("up", False))

    def test_an_edited_function_takes_its_new_score_as_max(self):
        self.assertEqual(judge(60.0, row(98.0), True), ("drop", False))
        self.assertEqual(judge(60.0, row(98.0, cur=60.0), True), ("reset", False))
        self.assertEqual(judge(99.0, row(98.0), True), ("up", False))
        self.assertEqual(judge(98.0, row(98.0), True), ("edited", False))
        self.assertEqual(judge(100.0, row(100.0), True), ("", True))

    def test_a_function_without_a_row_is_new(self):
        self.assertEqual(judge(50.0, None, False), ("new", False))


class Join(unittest.TestCase):
    def test_a_renamed_function_keeps_its_bank_row_and_its_earlier_score(self):
        old, new = ("u", "?Old@@YAXXZ"), ("u", "?New@@YAXXZ")
        previous = Previous({old: 98.0}, {old: 0x1000})
        found, = functions("u", {new: 61.0, ("v", "other"): 1.0}, previous,
                           {old: row(98.0, hist=100.0)}, {new: 0x1000},
                           lambda *_key: "old")
        self.assertEqual((found.before, found.best, found.hist), (98.0, 98.0, 100.0))
        self.assertTrue(found.moved)

    def test_a_name_that_labels_another_body_starts_fresh(self):
        key = ("u", "f")
        found, = functions("u", {key: 61.0}, Previous({}, {}), {key: row(98.0)},
                           {key: 0x2000}, lambda *_key: "old")
        self.assertEqual((found.best, found.before, found.kind), (None, None, "new"))


class Lines(unittest.TestCase):
    def report(self, after, before, bank, **options):
        rvas = {key: 0x1000 * n for n, key in enumerate(after, 1)}
        for n, key in enumerate(after, 1):
            if key in bank:
                bank[key]["addr"] = 0x1000 * n
        return unit_lines("u", functions("u", after, Previous(before, {}), bank,
                                         rvas, lambda *_key: "old"), **options)

    def test_a_collapsed_score_is_shown_although_max_holds(self):
        a, b = ("u", "a"), ("u", "b")
        lines = self.report({a: 60.0, b: 100.0}, {a: 98.0, b: 100.0},
                            {a: row(98.0, hist=99.0), b: row(100.0)})
        self.assertEqual(lines[0], "u: 1/2 at MAX 100, 1 below 100 now, 1 moved in this run")
        self.assertIn("      60.00   98.00   99.00  0x001000  a", lines)
        self.assertIn("      98.00   60.00  0x001000  a", lines)
        self.assertEqual(lines[-1], "  no MAX change")
        self.assertFalse(any(line.endswith("  b") for line in lines))

    def test_one_wrong_stack_slot_never_reads_as_exact(self):
        key = ("u", "a")
        lines = self.report({key: 99.9973}, {key: 100.0}, {key: row(100.0)})
        self.assertIn("      99.99  100.00  100.00  0x001000  a", lines)
        tried = trial_lines("u", [("try1", "a.cpp", {"a": 99.9973})], {"a": 100.0}, {}, {})
        self.assertIn("  *   99.99  100.00       -       -            a", tried)

    def test_the_structure_stands_below_its_function(self):
        key = ("u", "a")
        lines = self.report({key: 98.0}, {}, {key: row(98.0)}, apart={"a": "3 apart"})
        at = next(i for i, line in enumerate(lines) if line.endswith("  a"))
        self.assertEqual(lines[at + 1].strip(), "3 apart")

    def test_every_function_on_request_and_only_a_count_without_the_table(self):
        a, b = ("u", "a"), ("u", "b")
        bank = {a: row(98.0), b: row(100.0)}
        every = self.report({a: 98.0, b: 100.0}, {}, bank, every=True)
        self.assertTrue(any(line.endswith("  b") for line in every))
        brief = self.report({a: 98.0, b: 100.0}, {}, bank, table=False)
        self.assertEqual(len(brief), 2)

    def test_a_unit_without_functions(self):
        self.assertEqual(unit_lines("u", []), ["u: no paired functions in the report"])


class Trials(unittest.TestCase):
    def test_functions_that_differ_or_fall_short_are_listed(self):
        tree = {"a": 100.0, "b": 97.0, "c": 100.0}
        lines = trial_lines("u", [("try", "A.cpp", {"a": 50.0, "b": 97.0, "c": 100.0})], tree,
                            {("u", "a"): row(100.0)}, {("u", "a"): 0x1000})
        self.assertIn("  try: A.cpp: 1 exact, 0 up, 1 down", lines)
        self.assertEqual(lines[-2:], [
            "  *   50.00  100.00  100.00  100.00  0x001000  a",
            "      97.00   97.00       -       -            b"])

    def test_two_sources_stand_side_by_side(self):
        lines = trial_lines("u", [("try1", "A.cpp", {"a": 50.0}),
                                  ("try3", "C.cpp", {"a": 100.0})],
                            {"a": 100.0}, {}, {})
        self.assertEqual(lines[3].split()[:3], ["try1", "try3", "tree"])

    def test_every_column_says_how_far_apart_the_structure_is(self):
        lines = trial_lines("u", [("try1", "A.cpp", {"a": 0.0}), ("try2", "B.cpp", {"a": 0.0})],
                            {"a": 0.0, "b": 100.0}, {}, {}, apart={
                                "try1": {"a": "60 apart"}, "try2": {"a": "45 apart"},
                                "tree": {"a": "62 apart"}})
        at = next(i for i, line in enumerate(lines) if line.endswith("  a"))
        self.assertEqual([line.strip() for line in lines[at + 1:at + 4]], [
            "try1: 60 apart", "try2: 45 apart", "tree: 62 apart"])
        self.assertEqual(below({"a": 0.0, "b": 99.99, "c": 100.0}), {"a": 0.0, "b": 99.99})

    def test_nothing_to_list(self):
        lines = trial_lines("u", [("try", "A.cpp", {"a": 100.0})],
                            {"a": 100.0}, {}, {})
        self.assertEqual(lines[-1], "  every function is exact in every column")


if __name__ == "__main__":
    unittest.main()

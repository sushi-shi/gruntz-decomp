"""Three-way row merge of the review lists and the todo tables."""
import unittest

from gruntz.verify import merge_lists

HEAD = "# banner\nkey\tuses\tfingerprint\tverdict\tnote\n"


def review(*rows):
    return HEAD + "".join("\t".join(row) + "\n" for row in rows)


def merged(base, main, lane):
    text = merge_lists.merge(base, main, lane, ("key",), True)
    self_rows = [line.split("\t") for line in text.splitlines()[2:]]
    return {row[0]: row[1:] for row in self_rows}


class Reviews(unittest.TestCase):
    def test_each_side_keeps_the_rows_it_changed(self):
        base = review("a 1 f0 pending ".split(" "), "b 1 f0 pending ".split(" "),
                      "c 1 f0 pending ".split(" "))
        main = review("a 2 f0 keep main".split(" "), "b 2 f0 pending ".split(" "),
                      "c 1 f0 pending ".split(" "))
        lane = review("a 1 f0 pending ".split(" "), "b 1 f0 keep lane".split(" "),
                      "c 1 f0 pending ".split(" "))
        rows = merged(base, main, lane)
        self.assertEqual(rows["a"], ["2", "f0", "keep", "main"])
        self.assertEqual(rows["b"], ["1", "f0", "keep", "lane"])
        self.assertEqual(rows["c"], ["1", "f0", "pending", ""])

    def test_a_reviewers_verdict_outranks_a_reopened_row(self):
        base = review("a 1 f0 keep old".split(" "))
        main = review("a 1 f1 pending reopened".split(" "))
        lane = review("a 1 f0 todo lane".split(" "))
        self.assertEqual(merged(base, main, lane)["a"], ["1", "f0", "todo", "lane"])
        self.assertEqual(merged(base, lane, main)["a"], ["1", "f0", "todo", "lane"])

    def test_two_different_verdicts_keep_both_reasons(self):
        base = review("a 1 f0 pending ".split(" "))
        main = review("a 1 f0 keep main-reason".split(" "))
        lane = review("a 1 f0 todo lane-reason".split(" "))
        self.assertEqual(merged(base, main, lane)["a"],
                         ["1", "f0", "todo", "lane-reason (main had keep: main-reason)"])

    def test_added_and_deleted_rows(self):
        base = review("gone-in-main 1 f0 keep x".split(" "), "gone-in-lane 1 f0 keep x".split(" "),
                      "moved-on 1 f0 pending ".split(" "))
        main = review("gone-in-lane 1 f0 keep x".split(" "), "new-main 1 f0 pending ".split(" "))
        lane = review("gone-in-main 1 f0 keep x".split(" "), "moved-on 1 f0 keep y".split(" "),
                      "new-lane 1 f0 pending ".split(" "))
        self.assertEqual(set(merged(base, main, lane)), {"new-main", "moved-on", "new-lane"})

    def test_the_banner_and_the_column_count_stay(self):
        base = review("a 1 f0 pending ".split(" "))
        text = merge_lists.merge(base, base, base, ("key",), True)
        self.assertEqual(text, base)

    def test_lists_of_two_tool_versions_are_refused(self):
        other = "key\tverdict\tnote\na\tkeep\t\n"
        with self.assertRaises(ValueError):
            merge_lists.merge(HEAD, HEAD, other, ("key",), True)


class Todos(unittest.TestCase):
    def test_state_drops_unite_and_keep_the_higher_loss(self):
        head = "rva\tunit\tfunction\tlost_max\tcur\tcause\n"
        base = head + "0x1\tu\tf\t90.0\t80.0\told\n"
        main = base.replace("90.0\t80.0\told", "99.5\t81.0\tmain") + "0x2\tu\tg\t100.0\t9.0\tm\n"
        lane = base.replace("90.0\t80.0\told", "97.0\t82.0\tlane") + "0x3\tv\th\t100.0\t8.0\tl\n"
        text = merge_lists.merge(base, main, lane, ("unit", "function"), False)
        self.assertEqual(text.splitlines()[1:], [
            "0x1\tu\tf\t99.5\t82.0\tlane", "0x2\tu\tg\t100.0\t9.0\tm",
            "0x3\tv\th\t100.0\t8.0\tl"])


if __name__ == "__main__":
    unittest.main()

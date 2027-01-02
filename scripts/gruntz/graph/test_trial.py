"""The trials of a verb: what `--try` and `--count` give (no compiler)."""

import argparse
import contextlib
import io
import json
import tempfile
from pathlib import Path
from types import SimpleNamespace
import unittest
from unittest import mock

from gruntz.graph import trial
from gruntz.names_in_front.compiler import Count


def parsed(*argv):
    parser = argparse.ArgumentParser()
    trial.option(parser, "look at a trial")
    return trial.parse(parser, list(argv)).tries


class Options(unittest.TestCase):
    def test_without_either_there_is_no_trial(self):
        self.assertEqual(parsed(), [])

    def test_a_count_alone_is_of_the_tree(self):
        one, two = parsed("--count", "0", "--count", "40")
        self.assertEqual((one.more, two.more), (0, 40))
        self.assertEqual((two.source, two.files, two.told), (None, {}, {}))
        self.assertEqual(two.given, "the tree, 40 names more in front")

    def test_every_source_at_every_count(self):
        found = parsed("--try", "A.cpp", "--try", "include/X.h=B.h", "--count", "1", "--count", "2")
        self.assertEqual([(one.source and one.source.name, one.more) for one in found],
                         [("A.cpp", 1), ("A.cpp", 2), (None, 1), (None, 2)])
        self.assertEqual(found[2].files, {"include/X.h": Path("B.h")})

    def test_a_count_is_a_number(self):
        with self.assertRaises(SystemExit), contextlib.redirect_stderr(io.StringIO()):
            parsed("--count", "-4")


class Folders(unittest.TestCase):
    def test_every_file_that_is_not_the_trees(self):
        with tempfile.TemporaryDirectory() as work:
            tree, other = Path(work) / "tree", Path(work) / "other"
            for root, files in ((tree, {"include/A.h": "a", "src/B.cpp": "b"}),
                                (other, {"include/A.h": "a", "include/New.h": "n",
                                         "src/B.cpp": "b2", "src/notes.txt": "x"})):
                for place, text in files.items():
                    (root / place).parent.mkdir(parents=True, exist_ok=True)
                    (root / place).write_text(text)
            with mock.patch.object(trial, "REPO", tree):
                found = trial.variant(str(other))
                self.assertEqual(found.files, {
                    "include/New.h": other / "include/New.h", "src/B.cpp": other / "src/B.cpp"})
                with self.assertRaisesRegex(ValueError, "no file"):
                    trial.variant(str(tree))


class Counts(unittest.TestCase):
    def test_every_name_of_every_function_counts_so_much_more(self):
        from gruntz.names_in_front import trial as told
        with mock.patch.object(told, "own_counts", return_value={
                "f": Count(100, 900), "g": Count(0, 905)}):
            self.assertEqual(told.with_more(None, 7), {"f": Count(107, 907, (), 7),
                                                       "g": Count(0, 912, (), 7)})
            self.assertEqual(told.with_more(None, 0), {})


class Json(unittest.TestCase):
    def answers(self, *given):
        trials = [trial.variant(text) for text in given]

        @contextlib.contextmanager
        def tried(unit, one):
            yield SimpleNamespace(given=one.given)
        out = io.StringIO()
        with mock.patch.object(trial, "tried", tried), \
                mock.patch.object(trial, "missing", return_value=False), \
                contextlib.redirect_stdout(out), contextlib.redirect_stderr(io.StringIO()):
            rc = trial.as_json("u", trials, "verb", self.use)
        return rc, json.loads(out.getvalue())

    @staticmethod
    def use(made):
        if made.given == "bad.cpp":
            raise ValueError("no such function")
        return dict(roots=[1])

    def test_one_trial_is_one_object_and_several_a_list(self):
        self.assertEqual(self.answers("A.cpp"),
                         (0, {"unit": "u", "trial": "A.cpp", "roots": [1]}))
        rc, found = self.answers("A.cpp", "B.cpp")
        self.assertEqual((rc, [one["trial"] for one in found]), (0, ["A.cpp", "B.cpp"]))

    def test_a_trial_without_an_answer_fails_the_run(self):
        self.assertEqual(self.answers("bad.cpp"), (1, {}))
        rc, found = self.answers("A.cpp", "bad.cpp")
        self.assertEqual((rc, len(found)), (1, 1))


if __name__ == "__main__":
    unittest.main()

"""Which unedited functions moved since the bank, and what changed in front."""

import os
import subprocess
import tempfile
import unittest
from pathlib import Path
from unittest import mock

from gruntz.verify import moved as mv


def row(cur, best=100.0, fp="n1:a", addr=0x1000):
    return {"best": best, "cur": cur, "hist": best, "tries": 1, "fp": fp,
            "addr": addr, "state": ""}


class Moves(unittest.TestCase):
    def test_edited_functions_and_held_scores_are_left_out(self):
        base = {("u", "dip"): row(100.0), ("u", "held"): row(90.0, addr=0x1010),
                ("u", "edited"): row(100.0, fp="n1:b", addr=0x1020),
                ("u", "old"): row(97.0, addr=0x1030),
                ("u", "compgen"): row(100.0, fp="cpp:x", addr=0x1040)}
        cur = {("u", "dip"): 60.0, ("u", "held"): 90.0, ("u", "edited"): 50.0,
               ("v", "new"): 99.0, ("u", "compgen"): 80.0, ("u", "unbanked"): 10.0}
        rvas = {("u", "dip"): 0x1000, ("u", "held"): 0x1010, ("u", "edited"): 0x1020,
                ("v", "new"): 0x1030, ("u", "compgen"): 0x1040}
        found, edited = mv.moved(cur, base, lambda *_key: "n1:a", rvas)
        self.assertEqual(edited, 1)
        self.assertEqual([(m.unit, m.name, m.banked, m.now, m.was, m.unknown) for m in found],
                         [("u", "dip", 100.0, 60.0, "", False),
                          ("u", "compgen", 100.0, 80.0, "", True),
                          ("v", "new", 97.0, 99.0, "u old", False)])

    def test_the_rarest_changed_input_comes_first(self):
        headers = {"a.cpp": ["All.h", "Rare.h", "Same.h"], "b.cpp": ["All.h"],
                   "c.cpp": ["All.h"]}
        why = mv.causes({"a", "b"}, {"a": "a.cpp", "b": "b.cpp", "c": "c.cpp"},
                        {"All.h", "Rare.h", "a.cpp", "config/units.toml"}, headers.get)
        self.assertEqual(why, {"a": ["a.cpp", "Rare.h", "All.h", "config/units.toml"],
                               "b": ["All.h", "config/units.toml"]})

    def test_every_moved_function_with_the_edited_units_first(self):
        base = {("a", "f"): row(100.0, fp="n1:b"), ("a", "g"): row(90.0, addr=0x1010),
                ("b", "h"): row(80.0, addr=0x1020), ("c", "held"): row(70.0, addr=0x1030)}
        cur = {("a", "f"): 95.0, ("a", "g"): 91.0, ("b", "h"): 60.0, ("c", "held"): 70.0}
        found = mv.differences(cur, base, lambda *_key: "n1:a", {
            ("a", "f"): 0x1000, ("a", "g"): 0x1010, ("b", "h"): 0x1020, ("c", "held"): 0x1030})
        self.assertEqual([(m.name, m.edited) for m in found],
                         [("f", True), ("g", False), ("h", False)])
        text = mv.moved_lines(found, {"a": ["a.cpp", "X.h"], "b": ["X.h"]},
                              {"a": "a.cpp", "b": "b.cpp"}, "the bank (abc)")
        own, seen = (next(i for i, line in enumerate(text) if line.startswith("== " + head))
                     for head in ("in units whose own", "in units that only"))
        self.assertLess(own, seen)
        self.assertTrue(any("f  [edited]" in line for line in text[own:seen]))
        self.assertTrue(any(line.endswith("  h") for line in text[seen:]))
        self.assertEqual(text[-1], "3 function(s) moved since the bank (abc): 1 up, 2 down; "
                         "2 in 1 unit(s) whose own source changed, 1 in 1 that only saw a "
                         "header or a setting change")
        self.assertEqual(len(mv.moved_lines([], {}, {}, "x")), 1)

    def test_the_scores_of_a_clean_build_are_found_by_its_commit(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)

            def git(*argv):
                return subprocess.run(
                    ["git", "-c", "user.name=t", "-c", "user.email=t@t", *argv], cwd=root,
                    check=True, capture_output=True, text=True).stdout.strip()
            git("init", "-q")
            (root / "src").mkdir()
            (root / "src/a.cpp").write_text("one")
            git("add", ".")
            git("commit", "-q", "-m", "one")
            one = git("rev-parse", "HEAD")
            with mock.patch.object(mv, "REPO", root), \
                    mock.patch.dict(os.environ, {"GRUNTZ_STORE": str(root / "store")}), \
                    mock.patch("gruntz.verify.scores.load", lambda: {}), \
                    mock.patch("gruntz.verify.scores.functions",
                               lambda _doc: {("u", "f"): 97.5}), \
                    mock.patch("gruntz.verify.classify.scored_rvas",
                               lambda _cur: {("u", "f"): 0x1000}):
                self.assertIsNone(mv.kept(one))
                self.assertTrue(mv.keep())
                self.assertEqual(mv.kept(one), {("u", "f"): {"cur": 97.5, "best": 97.5,
                                                             "addr": 0x1000}})
                (root / "README").write_text("no input of a build")
                git("add", ".")
                git("commit", "-q", "-m", "two")
                self.assertIsNotNone(mv.kept("HEAD"))
                (root / "src/a.cpp").write_text("two")
                self.assertFalse(mv.keep())          # the tree is no commit
                git("commit", "-q", "-am", "three")
                self.assertIsNone(mv.kept("HEAD"))

    def test_the_report(self):
        one = mv.Moved("u", "f", 0x1000, 100.0, 60.0, 100.0, "", False)
        text = "\n".join(mv.lines([one], 2, {"u": ["h1", "h2", "h3", "h4", "h5"]}, "abcdef0123"))
        self.assertIn("1 unedited function(s)", text)
        self.assertIn("u: changed since: h1, h2, h3, h4 and 1 more", text)
        self.assertIn(" 100.00   60.00  100.00  0x001000  f", text)
        self.assertIn("none of its inputs", "\n".join(mv.lines([one], 0, {}, "abc")))


if __name__ == "__main__":
    unittest.main()

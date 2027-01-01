"""Which unedited functions moved since the bank, and what changed in front."""

import unittest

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

    def test_the_report(self):
        one = mv.Moved("u", "f", 0x1000, 100.0, 60.0, 100.0, "", False)
        text = "\n".join(mv.lines([one], 2, {"u": ["h1", "h2", "h3", "h4", "h5"]}, "abcdef0123"))
        self.assertIn("1 unedited function(s)", text)
        self.assertIn("u: changed since: h1, h2, h3, h4 and 1 more", text)
        self.assertIn(" 100.00   60.00  100.00  0x001000  f", text)
        self.assertIn("none of its inputs", "\n".join(mv.lines([one], 0, {}, "abc")))


if __name__ == "__main__":
    unittest.main()

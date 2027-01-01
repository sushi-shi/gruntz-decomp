"""The ledger's hashes under today's rule: every score stays, nothing is guessed."""

import unittest

from gruntz.verify import baseline
from gruntz.verify import fingerprint_text as text
from gruntz.verify.fingerprint_migrate import other_changes, plan
from gruntz.verify.fingerprints import FALLBACK, Fingerprint, Texts

F, EDITED, ZLIB, COMPGEN, PRIVATE, ABSENT = (
    ("u", name) for name in ("?F@@YAXXZ", "?E@@YAXXZ", "_adler", "??_GC@@UAEPAXI@Z",
                             "$anon_data_ab_0", "?Gone@@YAXXZ"))


def row(fp, addr, best=98.0, cur=61.0, hist=99.5, state=""):
    return {"best": best, "cur": cur, "hist": hist, "tries": 3, "fp": fp,
            "addr": addr, "state": state}


class Migration(unittest.TestCase):
    ROWS = {F: row("aaaaaaaaaaaa", 0x1000), EDITED: row("bbbbbbbbbbbb", 0x1010),
            ZLIB: row("cccccccccccc", 0x1020), COMPGEN: row("dddddddddddd", 0x1030),
            PRIVATE: row(FALLBACK + "ee", None, 100.0, 100.0, 100.0),
            ABSENT: row("ffffffffffff", 0x1050, state="absent")}
    BANKED = Texts({"src/U.cpp": ("n1:file", {0x1000: "n1:f", 0x1010: "n1:before"})})
    NOW = {F: "n1:f", EDITED: "n1:after", ZLIB: "n1:z"}

    def plan(self, rows=None, generated=frozenset({0x1030})):
        return plan(rows or self.ROWS, self.BANKED,
                    lambda *key: Fingerprint(self.NOW.get(key, FALLBACK + "n1:now")),
                    {"u": "src/U.cpp"}, {PRIVATE: 0x1040}, generated)

    def test_each_row_gets_the_hash_of_the_text_it_was_banked_for(self):
        found = self.plan()
        self.assertEqual({key: r["fp"] for key, r in found.rows.items()}, {
            F: "n1:f", EDITED: "n1:before", ZLIB: "n1:z", COMPGEN: FALLBACK + "n1:file",
            PRIVATE: FALLBACK + "n1:file", ABSENT: "ffffffffffff"})
        self.assertEqual((found.edited, found.missing), ([EDITED], []))
        self.assertEqual(found.rows[PRIVATE]["addr"], 0x1040)
        self.assertEqual(found.counts["rows that change"], 5)

    def test_no_other_column_changes(self):
        found = self.plan()
        before, after = baseline.render(self.ROWS), baseline.render(found.rows)
        self.assertNotEqual(before, after)
        self.assertEqual(other_changes(before, after), [])
        found.rows[F]["best"] = 97.0
        self.assertEqual(len(other_changes(before, baseline.render(found.rows))), 1)

    def test_a_text_nobody_finds_is_missing(self):
        found = self.plan(generated=frozenset())
        self.assertEqual(found.missing, [COMPGEN])
        self.assertEqual(found.rows[COMPGEN]["fp"], "dddddddddddd")

    def test_the_whole_file_stands_in_by_the_same_rule(self):
        whole, _labels = text.read("int g_a;\nvoid f() {}\n")
        self.assertEqual(whole, text.read("int  g_b; // x\nvoid h() {}")[0])


if __name__ == "__main__":
    unittest.main()

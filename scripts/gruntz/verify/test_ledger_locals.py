"""A bare-number row follows its local variable through a rename, and only then."""

import unittest

from gruntz.core import cxx
from gruntz.verify import constants_ledger, ledger
from gruntz.verify.ledger_locals import definitions, read, successors
from gruntz.verify.ledger_renames import Renames

PLAY = "src/G/Play.cpp"
HEAD = "value:c:Play.cpp@S@CPlay@F@Scroll#I#@"

OLD = """
i32 CPlay::Scroll(i32 dist) {
    i32 a = 0;
    i32 b = 4;
    a = Step(a, dist);
    b = b + a;
    Place(a, b);
    return b;
}
"""


def row(key, values="4", owner=PLAY, sites=1):
    return {"key": key, "kind": key.split(":")[0], "destination": key.split("@")[-1],
            "type": "i32", "values": values, "sites": sites, "owner": owner, "files": 1,
            "candidates": "", "named_here": 0, ledger.MACHINE: ledger.PENDING,
            ledger.HIDDEN: values}


def committed(*rows):
    """(key, values, verdict) as a reviewed list."""
    out = ledger.merge(constants_ledger.SPEC, [],
                       [row(key, values) for key, values, _v in rows]).rows
    for made, (_key, _values, verdict) in zip(out, rows):
        made[ledger.VERDICT], made[ledger.NOTE] = verdict, "why"
    return out


class Locals(unittest.TestCase):
    def merge(self, old_rows, new_rows, new_text, old_text=OLD, words=(), **files):
        renames = Renames()
        for pair in words:
            renames.word(*pair)
        renames.before = {PLAY: old_text}.get
        now = {PLAY: new_text, **files}
        renames.now = lambda path: now.get(path, "")
        merged = ledger.merge(constants_ledger.SPEC, committed(*old_rows), new_rows,
                              renames)
        return merged, {r["key"]: (r[ledger.VERDICT], r[ledger.NOTE])
                        for r in merged.rows}

    def test_a_renamed_local_keeps_its_verdict(self):
        new = OLD.replace("a", "offset").replace("offsetnd", "and") \
            .replace("Ploffsety", "Play").replace("Ploffsetce", "Place")
        self.assertIn("offset = Step(offset, dist)", new)
        merged, rows = self.merge([(HEAD + "a", "0", "keep"), (HEAD + "b", "4", "named")],
                                  [row(HEAD + "offset", "0"), row(HEAD + "b")], new)
        self.assertEqual(rows[HEAD + "offset"], ("keep", "renamed from a. why"))
        self.assertEqual(rows[HEAD + "b"], ("named", "why"))
        self.assertEqual((merged.reopened, merged.vanished, merged.added), ([], [], []))

    def test_two_locals_renamed_at_once_go_by_their_places(self):
        """Both hold the same value, so only the text tells them apart."""
        new = """i32 CPlay::Scroll(i32 dist) {
            i32 first = 4; i32 last = 4;
            first = Step(first, dist); last = last + first;
            Place(first, last); return last; }"""
        _merged, rows = self.merge(
            [(HEAD + "a", "4", "keep"), (HEAD + "b", "4", "count/size")],
            [row(HEAD + "last"), row(HEAD + "first")], new, OLD.replace("= 0", "= 4"))
        self.assertEqual(rows[HEAD + "first"][0], "keep")
        self.assertEqual(rows[HEAD + "last"][0], "count/size")

    def test_two_locals_that_exchange_their_names_are_followed(self):
        new = """i32 CPlay::Scroll(i32 dist) {
            i32 b = 0; i32 a = 4; b = Step(b, dist); a = a + b;
            Place(b, a); return a; }"""
        merged, rows = self.merge(
            [(HEAD + "a", "0", "keep"), (HEAD + "b", "4", "named")],
            [row(HEAD + "a", "4"), row(HEAD + "b", "0")], new)
        self.assertEqual(rows, {HEAD + "b": ("keep", "renamed from a. why"),
                                HEAD + "a": ("named", "renamed from b. why")})
        self.assertEqual((merged.reopened, merged.vanished), ([], []))

    def test_a_changed_value_under_one_name_reopens_as_ever(self):
        _merged, rows = self.merge([(HEAD + "a", "0", "keep"), (HEAD + "b", "4", "named")],
                                   [row(HEAD + "a", "7"), row(HEAD + "b")],
                                   OLD.replace("a = 0", "a = 7"))
        self.assertEqual(rows[HEAD + "a"],
                         ("pending", "reopened (was keep; changed: values) why"))

    def test_a_removed_local_leaves_nothing(self):
        """`a` is gone and an unrelated `c` is new, with the same value; another
        function renamed its own `a` to `c`, which must not count here."""
        new = """i32 CPlay::Scroll(i32 dist) {
            i32 b = 4;
            b = b + Step(0, dist);
            Place(0, b);
            for (i32 c = 0; c < dist; c++) { Draw(c); }
            return b; }"""
        merged, rows = self.merge([(HEAD + "a", "0", "keep"), (HEAD + "b", "4", "named")],
                                  [row(HEAD + "b"), row(HEAD + "c", "0")], new,
                                  words=[("a", "c", 9)])
        self.assertEqual(rows[HEAD + "c"], ("pending", ""))
        self.assertEqual([r["key"] for r in merged.vanished], [HEAD + "a"])

    def test_one_of_two_is_removed_and_the_other_renamed(self):
        new = """i32 CPlay::Scroll(i32 dist) {
            i32 total = 4; total = total + dist; Place(0, total); return total; }"""
        merged, rows = self.merge([(HEAD + "a", "4", "keep"), (HEAD + "b", "4", "named")],
                                  [row(HEAD + "total")], new, OLD.replace("= 0", "= 4"))
        self.assertEqual(rows[HEAD + "total"][0], "named")
        self.assertEqual([r["key"] for r in merged.vanished], [HEAD + "a"])

    def test_the_name_of_a_removed_local_is_given_to_another(self):
        """The old `b` is gone and `a` is called `b` now: the verdict of the old
        `b` must not stay under the key."""
        new = """i32 CPlay::Scroll(i32 dist) {
            i32 b = 0; b = Step(b, dist); Place(b, 4); return 4 + b; }"""
        merged, rows = self.merge([(HEAD + "a", "0", "keep"), (HEAD + "b", "4", "named")],
                                  [row(HEAD + "b", "0")], new)
        self.assertEqual(rows[HEAD + "b"][0], "keep")
        self.assertEqual([r["key"] for r in merged.vanished], [HEAD + "b"])

    def test_a_parameter_and_the_signature_change_together(self):
        new = OLD.replace("i32 dist", "u32 distance").replace("dist)", "distance)")
        changed = HEAD.replace("#I#", "#i#")
        _merged, rows = self.merge([(HEAD + "dist/via:+[1]", "1", "arithmetic")],
                                   [row(changed + "distance/via:+[1]", "1")], new)
        self.assertEqual(rows[changed + "distance/via:+[1]"][0], "arithmetic")

    def test_another_kind_of_site_is_another_row(self):
        new = OLD.replace("i32 b = 4", "i32 sum = 4").replace("b = b", "sum = sum") \
            .replace("a, b", "a, sum").replace("return b", "return sum")
        merged, rows = self.merge([(HEAD + "b", "4", "named")],
                                  [row(HEAD.replace("value", "operand(<)") + "sum")], new)
        self.assertEqual([v for v, _n in rows.values()], ["pending"])
        self.assertEqual(len(merged.vanished), 1)

    def test_a_function_that_moved_to_another_file(self):
        there = "src/G/Scroll.cpp"
        moved = HEAD.replace("Play.cpp", "Scroll.cpp")
        _merged, rows = self.merge([(HEAD + "b", "4", "named")],
                                   [row(moved + "b", owner=there)], "", **{there: OLD})
        self.assertEqual(rows[moved + "b"], ("named", f"renamed from {HEAD}b. why"))

    def test_a_local_of_a_macro_and_a_missing_text_change_nothing(self):
        _merged, rows = self.merge([(HEAD + "px_", "1", "keep")], [row(HEAD + "px_", "1"),
                                                                   row(HEAD + "b")], OLD)
        self.assertEqual(rows[HEAD + "px_"], ("keep", "why"))
        _merged, rows = self.merge([(HEAD + "a", "0", "keep")], [row(HEAD + "c", "0")],
                                   "", words=[("a", "c")])
        self.assertEqual(rows[HEAD + "c"][0], "keep")          # the words decide


class Reading(unittest.TestCase):
    def test_keys(self):
        found = read("operand(<):c:ZDArray.h@ST>1#T@zDArray@F@~zDArray#1@i/via:+[1]")
        self.assertEqual((found.kind, found.name, found.local, found.site),
                         ("operand(<)", "~zDArray", "i", "/via:+[1]"))
        for other in ("value:c:@S@CPlay@FI@m_x", "return:c:@S@CPlay@F@Scroll#I#",
                      "call:c:@F@memcpy:argument:2", "nodest:Play.cpp:Scroll():call-argument"):
            self.assertIsNone(read(other))

    def test_definitions_not_calls(self):
        text = """void F(int a);
            CPlay::CPlay(int x) : CBase(x), m_x(1) { F(x); }
            CPlay::~CPlay() { F(0); }
            int CPlay::F(int b) const { if (b) { return G(b); } return 0; }"""
        tokens = cxx.tokens(text)
        self.assertEqual("".join(definitions(tokens, "CPlay")),
                         "(intx):CBase(x),m_x(1){F(x);}")
        self.assertEqual("".join(definitions(tokens, "~CPlay")), "(){F(0);}")
        self.assertEqual("".join(definitions(tokens, "F")),
                         "(intb)const{if(b){returnG(b);}return0;}")
        self.assertEqual(definitions(tokens, "G"), [])

    def test_a_split_local_has_both_successors(self):
        old = cxx.tokens("int p = 1; A(p); B(p); p = 2; C(p); D(p); E(p);")
        new = cxx.tokens("int x = 1; A(x); B(x); int y = 2; C(y); D(y); E(y);")
        self.assertEqual(sorted(successors(old, new, {"p"}, {"x", "y"})["p"]), ["x", "y"])


if __name__ == "__main__":
    unittest.main()

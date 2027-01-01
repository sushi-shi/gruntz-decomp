"""The hand-kept tables of compiler-generated data against the tree's objects."""

import unittest

from gruntz.retail_labels import Claim
from gruntz.verify import stale_names
from gruntz.verify.stale_names import Objects


def claim(name, unit="", kind="copy", rva=0x1000):
    return Claim(rva, name, "data", "x", 4, unit, {"class": kind})


SYMBOLS = {"_E$S", "??0CDirection@@QAE@HH@Z", "?Turn@CGrunt@@QAEXVCDirection@@@Z",
           "??_7CGrunt@@6B@", "??_7?$zSymTab@H@@6BzErrHandling@@@", "??_C@_00A@?$AA@"}
COMMON = "?seed@?1??Roll@@YAHXZ@4HA"
FOUND = Objects({"grunt": SYMBOLS, "play": {"_E$S"}}, {COMMON}, SYMBOLS | {COMMON})
SPELLED = {
    "??_7CGrunt@@6B@": "const CGrunt::`vftable'",
    "??_7CHero@@6B@": "const CHero::`vftable'",
    "??_7CDirection@@6B@": "const CDirection::`vftable'",
    "??_7?$zSymTab@H@@6B@": "const zSymTab<int>::`vftable'",
    "?E_229318@@3VCDirection@@A": "class CDirection E_229318",
    "?E_229318@@3VCoord@@A": "class Coord E_229318",
    **{f"?E_{n}00000@@3VCoord@@A": f"class Coord E_{n}00000" for n in "12345"},
}


class Stale(unittest.TestCase):
    def found(self, vtables=(), compgen=()):
        return stale_names.stale(list(vtables), list(compgen), FOUND, SPELLED)

    def test_names_that_the_objects_have_pass(self):
        self.assertEqual(self.found(
            [claim("??_7CGrunt@@6B@"), claim("??_7?$zSymTab@H@@6B@")],
            [claim("?E_229318@@3VCDirection@@A", "grunt"), claim("_E$S", "play"),
             claim("??_C@_00A@?$AA@", "grunt"), claim(COMMON, kind="common")]), [])

    def test_guard_bytes_have_no_name(self):
        self.assertEqual(self.found(compgen=[claim("$S2383636", "play"),
                                             claim("_$S58$S", "play")]), [])

    def test_the_vtable_of_a_renamed_class(self):
        line, = self.found([claim("??_7CHero@@6B@", rva=0x1e7004)])
        self.assertIn("data_vtables.tsv: no object of the tree names CHero", line)
        self.assertIn("0x1e7004 ??_7CHero@@6B@", line)

    def test_a_class_without_a_vtable(self):
        line, = self.found([claim("??_7CDirection@@6B@")])
        self.assertIn("has a vtable of this class", line)

    def test_a_copy_declared_with_a_renamed_class(self):
        line, = self.found(compgen=[claim("?E_229318@@3VCoord@@A", "grunt")])
        self.assertIn("data_compgen.tsv: no object of the tree names Coord", line)

    def test_a_copy_its_owner_does_not_have(self):
        lines = self.found(compgen=[claim("_W$S", "grunt"), claim("_E$S", "gone")])
        self.assertIn("grunt.obj has no such symbol", lines[0])
        self.assertIn("its owner gone has no object", lines[1])

    def test_a_common_that_nobody_emits(self):
        line, = self.found(compgen=[claim("?seed@?1??Throw@@YAHXZ@4HA", kind="common")])
        self.assertIn("emits this COMMON", line)

    def test_rows_of_one_cause_are_one_line(self):
        line, = self.found(compgen=[claim(f"?E_{n}00000@@3VCoord@@A", "grunt") for n in "12345"])
        self.assertIn("E_100000", line)
        self.assertIn("and 2 more rows", line)


if __name__ == "__main__":
    unittest.main()

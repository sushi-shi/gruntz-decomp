"""The units' own copies of a header static."""

import unittest

from gruntz.verify import assert_relocs


class Copies(unittest.TestCase):
    ROWS = [(0x2448d8, "?N_2448d8@@3VCDirection@@A", "grunt"), (0x244980, "_N$S", "gruntcombat"),
            (0x245cc8, "?s_rcVersion_245cc8@@3VCRect@@A", "menustate"),
            (0x1000, "?table_2@@3HA", "other")]

    def resolver(self):
        made = object.__new__(assert_relocs.Resolver)
        made.copies = assert_relocs.copies_of_units(self.ROWS)
        made.names = {"_N": {0x244980}, "_s_rcVersion": {0x9fdf0, 0x9fe10}, "_own": {0x2000}}
        return made

    def test_a_name_that_only_looks_labelled_is_no_copy(self):
        self.assertEqual(assert_relocs.copies_of_units(self.ROWS), {
            "N": {"grunt": 0x2448d8, "gruntcombat": 0x244980}, "s_rcVersion": {"menustate": 0x245cc8}})

    def test_each_unit_has_its_own_copy(self):
        made = self.resolver()
        self.assertEqual(made.rva_of("_N$S67307", "grunt"), {0x2448d8})
        self.assertEqual(made.rva_of("_N$S67293", "gruntcombat"), {0x244980})
        self.assertEqual(made.rva_of("_s_rcVersion$S67494", "menustate"), {0x245cc8})

    def test_a_unit_without_a_known_copy_is_not_judged_by_another_ones(self):
        self.assertEqual(self.resolver().rva_of("_N$S1", "play"), set())

    def test_other_statics_resolve_by_name(self):
        self.assertEqual(self.resolver().rva_of("_own$S12", "play"), {0x2000})


if __name__ == "__main__":
    unittest.main()

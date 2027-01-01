"""A renamed row keeps its review; a row that changed otherwise does not."""

import argparse
import tempfile
import unittest
from pathlib import Path

from gruntz.verify import constants_ledger, globals_ledger, ledger, names_ledger
from gruntz.verify.ledger_renames import (Renames, add_arguments, from_arguments,
                                          identifier_votes, read_diff, read_units)

DIFF = """diff --git a/include/G/Grunt.h b/include/G/Unit.h
similarity index 90%
rename from include/G/Grunt.h
rename to include/G/Unit.h
--- a/include/G/Grunt.h
+++ b/include/G/Unit.h
@@ -10 +10 @@ class CGrunt {
-    i32 m_pad10;
+    i32 m_health;
@@ -20,2 +20,3 @@ void CGrunt::Step() {
-    Walk(m_pad10, 4);
-    return m_other;
+    Walk(
+        m_health, 5);
+    return m_other;
"""


def renames(*pairs, diff=""):
    made = Renames()
    read_diff(made, diff)
    for old, new in pairs:
        made.given(old, new)
    return made


def name_row(key, owner="include/G/Grunt.h", provenance="ours", flags="",
             machine=ledger.PENDING):
    kind, name = key.split(":", 1)
    return {"key": key, "kind": kind, "name": name.split("@")[0], "owner": owner,
            "uses": 1, "provenance": provenance, "evidence": "", "flags": flags,
            "thunk": "", ledger.MACHINE: machine}


def constant_row(key, sites=1, values="4", owner="src/G/Play.cpp"):
    return {"key": key, "kind": key.split(":")[0], "destination": key, "type": "i32",
            "values": values, "sites": sites, "owner": owner, "files": 1,
            "candidates": "", "named_here": 0, ledger.MACHINE: ledger.PENDING,
            ledger.HIDDEN: values}


def reviewed(spec, row, verdict, note="why"):
    rows = ledger.merge(spec, [], [row]).rows
    rows[0][ledger.VERDICT], rows[0][ledger.NOTE] = verdict, note
    return rows


class Sources(unittest.TestCase):
    def test_a_diff_gives_moved_files_and_identifiers_in_place(self):
        made = renames(diff=DIFF)
        self.assertEqual(dict(made.votes["m_pad10"]), {"m_health": 2})
        self.assertIn("Unit.h", made.votes["Grunt.h"])
        self.assertNotIn("m_other", made.votes)

    def test_lines_that_differ_in_more_than_names_give_only_what_lines_up(self):
        votes = identifier_votes("a = Get(m_x);", "if (b) { a = Get(m_y); }")
        self.assertEqual(dict(votes), {("m_x", "m_y"): 1})
        self.assertEqual(dict(identifier_votes("return 4;", "return FOUR;")), {})

    def test_the_arguments(self):
        with tempfile.TemporaryDirectory() as directory:
            table = Path(directory) / "renames.tsv"
            table.write_text("# old\tnew\nfield:CFoo::m_a\tfield:CFoo::m_b\n")
            parser = argparse.ArgumentParser()
            parser.set_defaults(gate=False, todo=False, stats=False)
            add_arguments(parser)
            made = from_arguments(table, parser.parse_args(
                ["--renames", str(table), "--rename", "CFoo=CBar", "--renames-since", "HEAD"]))
            self.assertIn("field:CFoo::m_b", made.later("field:CFoo::m_a"))
            self.assertIn("method:CBar::Run", made.later("method:CFoo::Run"))
            with self.assertRaises(ValueError):
                from_arguments(table, parser.parse_args(
                    ["--rename", "CFoo", "--renames-since", "HEAD"]))


class Names(unittest.TestCase):
    SPEC = names_ledger.SPEC

    def merge(self, committed, current, made=None):
        return ledger.merge(self.SPEC, committed, current, made or Renames())

    def test_a_renamed_class_keeps_the_reviews_of_its_members(self):
        old = reviewed(self.SPEC, name_row("method:CGrunt::Step"), "proven", "a string says so")
        merged = self.merge(old, [name_row("method:CUnit::Step")], renames(("CGrunt", "CUnit")))
        row, = merged.rows
        self.assertEqual((row[ledger.VERDICT], row[ledger.NOTE]),
                         ("proven", "renamed from CGrunt::Step. a string says so"))
        self.assertEqual(merged.carried,
                         [("method:CGrunt::Step", "method:CUnit::Step", "proven")])
        self.assertFalse(merged.added or merged.vanished or merged.reopened)
        # and the list is in step afterwards
        self.assertTrue(self.merge(merged.rows, [name_row("method:CUnit::Step")]).in_step)

    def test_a_carried_out_rename_is_kept_without_any_diff(self):
        old = reviewed(self.SPEC, name_row("field:CGrunt::m_pad10", flags="address-name"),
                       "rename:m_health", "drawn as the bar")
        merged = self.merge(old, [name_row("field:CGrunt::m_health")])
        self.assertEqual((merged.rows[0][ledger.VERDICT], merged.rows[0][ledger.NOTE]),
                         ("keep", "renamed from CGrunt::m_pad10. drawn as the bar"))

    def test_a_proven_new_name_takes_the_machine_verdict(self):
        old = reviewed(self.SPEC, name_row("class:COld"), "rename:CNew", "RTTI says CNew")
        merged = self.merge(old, [name_row("class:CNew", provenance="rtti",
                                           machine="auto:rtti")])
        self.assertEqual((merged.rows[0][ledger.VERDICT], merged.rows[0][ledger.NOTE]),
                         ("auto:rtti", "renamed from COld. RTTI says CNew"))

    def test_another_name_than_the_verdict_asked_for_reopens(self):
        old = reviewed(self.SPEC, name_row("field:CGrunt::m_a"), "rename:m_health")
        merged = self.merge(old, [name_row("field:CGrunt::m_life", flags="key-text")],
                            renames(("m_a", "m_life")))
        self.assertEqual(merged.rows[0][ledger.VERDICT], "pending")
        self.assertIn("was rename:m_health", merged.rows[0][ledger.NOTE])

    def test_a_renamed_file_reopens_nothing_and_a_moved_item_does(self):
        old = reviewed(self.SPEC, name_row("class:CUnit"), "keep")
        for made, in_step in ((renames(("include/G/Grunt.h", "include/G/Unit.h")), True),
                              (Renames(), False)):
            merged = self.merge(old, [name_row("class:CUnit", owner="include/G/Unit.h")], made)
            self.assertEqual(merged.in_step, in_step)

    def test_a_word_renamed_in_one_class_only(self):
        old = reviewed(self.SPEC, name_row("field:CA::m_x"), "keep") \
            + reviewed(self.SPEC, name_row("field:CB::m_x"), "todo")
        merged = self.merge(old, [name_row("field:CA::m_y"), name_row("field:CB::m_x")],
                            renames(("CA::m_x", "CA::m_y")))
        self.assertEqual({row["key"]: row[ledger.VERDICT] for row in merged.rows},
                         {"field:CA::m_y": "keep", "field:CB::m_x": "todo"})

    def test_a_name_that_changes_hands(self):
        """One class takes the name another gives up."""
        old = reviewed(self.SPEC, name_row("class:CTrigger"), "keep", "the grunts") \
            + reviewed(self.SPEC, name_row("class:CContainer"), "proven", "the tiles")
        merged = self.merge(old, [name_row("class:CTrigger"), name_row("class:CGrunts")],
                            renames(("CTrigger", "CGrunts"), ("CContainer", "CTrigger")))
        self.assertEqual({row["key"]: (row[ledger.VERDICT], row[ledger.NOTE])
                          for row in merged.rows},
                         {"class:CGrunts": ("keep", "renamed from CTrigger. the grunts"),
                          "class:CTrigger": ("proven", "renamed from CContainer. the tiles")})
        # a row that stays where it is keeps its key
        merged = self.merge(old, [name_row("class:CTrigger")],
                            renames(("CContainer", "CTrigger")))
        self.assertEqual((merged.rows[0][ledger.NOTE], len(merged.vanished)),
                         ("the grunts", 1))

    def test_two_rows_for_one_new_name_are_undecided(self):
        old = reviewed(self.SPEC, name_row("field:CA::m_x"), "keep") \
            + reviewed(self.SPEC, name_row("field:CA::m_y"), "todo")
        merged = self.merge(old, [name_row("field:CA::m_z")],
                            renames(("m_x", "m_z"), ("m_y", "m_z")))
        self.assertEqual(sorted(key for key, _new in merged.undecided),
                         ["field:CA::m_x", "field:CA::m_y"])
        self.assertEqual((merged.rows[0][ledger.VERDICT], merged.carried), ("pending", []))

    def test_what_stays_ambiguous_is_reported_and_not_carried(self):
        old = reviewed(self.SPEC, name_row("field:CA::m_x"), "keep")
        merged = self.merge(old, [name_row("field:CA::m_y"), name_row("field:CA::m_z")],
                            renames(("m_x", "m_y"), ("field:CA::m_x", "field:CA::m_y")))
        self.assertEqual(merged.rows[0][ledger.VERDICT], "keep")
        both = Renames()
        both.word("m_x", "m_y")
        both.word("m_x", "m_z")
        merged = self.merge(old, [name_row("field:CA::m_y"), name_row("field:CA::m_z")], both)
        self.assertEqual(merged.undecided,
                         [("field:CA::m_x", ["field:CA::m_y", "field:CA::m_z"])])
        self.assertEqual((len(merged.added), len(merged.vanished)), (2, 1))

    def test_without_renames_the_gate_sees_a_new_and_a_vanished_row(self):
        old = reviewed(self.SPEC, name_row("class:COld"), "rename:CNew")
        self.assertEqual(len(ledger.check(self.SPEC, old, [name_row("class:CNew")])), 2)


class Constants(unittest.TestCase):
    SPEC = constants_ledger.SPEC
    LOCAL = "value:c:Play.cpp@S@CPlay@F@Load#I#*$@S@CNetPacket#@i"

    def carried(self, new, made, **changes):
        old = reviewed(self.SPEC, constant_row(self.LOCAL), "count/size")
        return ledger.merge(self.SPEC, old, [constant_row(new, **changes)], made)

    def test_function_type_local_and_file_names_in_a_key(self):
        for pair, new in (
                (("Load", "Open"), self.LOCAL.replace("@Load#", "@Open#")),
                (("CNetPacket", "CPacket"), self.LOCAL.replace("CNetPacket", "CPacket")),
                (("i", "slot"), self.LOCAL.replace("@i", "@slot")),
                (("Play.cpp", "Game.cpp"), self.LOCAL.replace("Play.cpp", "Game.cpp"))):
            merged = self.carried(new, renames(pair))
            self.assertEqual(merged.rows[0][ledger.VERDICT], "count/size", new)
            self.assertIn("renamed from", merged.rows[0][ledger.NOTE])

    def test_a_changed_signature_keeps_the_review_of_the_locals(self):
        new = "value:c:Play.cpp@S@CPlay@F@Load#$@E@Mode#S#@i"
        merged = self.carried(new, Renames())
        self.assertEqual(merged.rows[0][ledger.VERDICT], "count/size")
        self.assertEqual(constants_ledger.skeleton(new), constants_ledger.skeleton(self.LOCAL))

    def test_other_values_under_a_new_name_reopen(self):
        merged = self.carried(self.LOCAL.replace("@Load#", "@Open#"),
                              renames(("Load", "Open")), values="5")
        self.assertEqual(merged.rows[0][ledger.VERDICT], "pending")
        self.assertIn("reopened (was count/size; changed: values)", merged.rows[0][ledger.NOTE])


class Globals(unittest.TestCase):
    SPEC = globals_ledger.SPEC

    def row(self, name, type_name, text):
        base = dict.fromkeys(self.SPEC.mechanical, "")
        return {**base, "key": "0x00245000", "rva": "0x00245000", "name": name,
                "decorated": f"?{name}@@3V{type_name}@@A",
                ledger.HIDDEN: globals_ledger.text_digests([text]), ledger.SPELLED: text}

    def merged(self, verdict, note, new, made):
        old = reviewed(self.SPEC, self.row("g_mgr", "CAreaMgr", "CAreaMgr g_mgr ;"),
                       verdict, note)
        return ledger.merge(self.SPEC, old, [new], made).rows[0]

    def test_a_renamed_type_reopens_nothing(self):
        row = self.merged("ok", "fits", self.row("g_mgr", "CAreas", "CAreas g_mgr ;"),
                          renames(("CAreaMgr", "CAreas")))
        self.assertEqual((row[ledger.VERDICT], row[ledger.NOTE]), ("ok", "fits"))

    def test_a_carried_out_rename_is_ok_and_another_one_reopens(self):
        new = self.row("g_areas", "CAreaMgr", "CAreaMgr g_areas ;")
        made = renames(("g_mgr", "g_areas"))
        self.assertEqual(self.merged("rename", "to g_areas", new, made)[ledger.VERDICT], "ok")
        self.assertEqual(self.merged("rename", "to g_zones", new, made)[ledger.VERDICT],
                         "pending")

    def test_a_changed_type_still_reopens(self):
        row = self.merged("ok", "", self.row("g_mgr", "CAreas", "const CAreas g_mgr ;"),
                          renames(("CAreaMgr", "CAreas")))
        self.assertEqual(row[ledger.VERDICT], "pending")


class Units(unittest.TestCase):
    def test_a_unit_follows_its_renamed_source(self):
        made = renames(diff=DIFF.replace("include/G/Grunt.h", "src/G/Grunt.cpp")
                       .replace("include/G/Unit.h", "src/G/Unit.cpp"))
        read_units(made, [{"unit": "grunt", "source": "src/G/Grunt.cpp"},
                          {"unit": "play", "source": "src/G/Play.cpp"}],
                   [{"unit": "unit", "source": "src/G/Unit.cpp"},
                    {"unit": "level", "source": "src/G/Play.cpp"}])
        self.assertTrue(made.leads("grunt", "unit") and made.leads("play", "level"))
        self.assertFalse(made.leads("grunt", "level"))


class ChangesFile(unittest.TestCase):
    def test_every_key_is_in_the_file(self):
        spec = names_ledger.SPEC
        old = [row for n in range(12) for row in
               reviewed(spec, name_row(f"field:CA::m_gone{n}x"), "keep")]
        merged = ledger.merge(spec, old, [name_row(f"field:CB::m_new{n}x") for n in range(20)])
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "changes.tsv"
            ledger.write_changes(spec, merged, path)
            lines = path.read_text().splitlines()
        self.assertEqual(sum(line.startswith("new\t") for line in lines), 20)
        self.assertEqual(sum(line.startswith("vanished\t") for line in lines), 12)


if __name__ == "__main__":
    unittest.main()

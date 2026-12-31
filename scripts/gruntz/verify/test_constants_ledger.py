"""Destination groups, machine verdicts and the reopen fingerprint."""

import tempfile
import unittest
from pathlib import Path

from gruntz.verify import constants
from gruntz.verify import constants_ledger as cl
from gruntz.verify import ledger
from gruntz.verify.constants import Site


def site(key="value:c:@S@C@FI@m_x", value=0, *, file="src/A/One.cpp", offset=1,
         traits="", classification="numeric", scope="function-body",
         group="trivial-function-literal", coverage="ast", function="F()",
         label="value C::m_x", dest_type="i32"):
    return Site(file, 1, 1, offset, function, scope, str(value), value,
                classification, "", "", group, "", "", key, label, coverage,
                traits, dest_type)


class KeyTests(unittest.TestCase):
    def test_byte_offsets_leave_the_key(self):
        self.assertEqual(
            cl.stable_key("value:c:One.cpp@33491@S@C@F@Run#@i"),
            "value:c:One.cpp@S@C@F@Run#@i")
        self.assertEqual(
            cl.stable_key("operand(<=):c:Pages.h@3151@S@R@F@Set#I#@w/via:+[1]"),
            "operand(<=):c:Pages.h@S@R@F@Set#I#@w/via:+[1]")
        external = "call:c:@S@CFoo@F@Bar#I#:argument:1"
        self.assertEqual(cl.stable_key(external), external)

    def test_what_is_a_row(self):
        self.assertIsNone(cl.group_key(site(group="source-label", coverage="lexical")))
        self.assertIsNone(cl.group_key(site(scope="named-enum-definition")))
        self.assertEqual(cl.group_key(site(key="", group="resource-script",
                                           coverage="lexical", file="src/G/G.rc")),
                         "resource:G.rc")
        self.assertEqual(cl.group_key(site(key="", group="unparsed-source",
                                           coverage="lexical")), "unparsed:One.cpp")
        self.assertEqual(cl.group_key(site(key="", group="arithmetic")),
                         "nodest:One.cpp:F():arithmetic")
        self.assertEqual(cl.group_key(site(key="value:c:One.cpp@12@F@f#@i")),
                         "value:c:One.cpp@F@f#@i")

    def test_site_count_buckets(self):
        self.assertEqual([cl.bucket(n) for n in (0, 1, 2, 3, 4, 7, 8, 100)],
                         ["0", "1", "2-3", "2-3", "4-7", "4-7", "8-15", "64-127"])


class MachineVerdictTests(unittest.TestCase):
    def verdict(self, kind, values, *traits, label="value C::m_x", **changes):
        sites = [site(traits=one, **changes) for one in traits]
        return cl.machine_verdict(kind, label, set(values), sites)

    def test_trivial_groups(self):
        integer = "type:integer"
        self.assertEqual(self.verdict("value", {0, 1}, f"loop,local,{integer}",
                                      f"loop,{integer}"), "auto:loop-counter")
        self.assertEqual(self.verdict("value", {0}, f"init,local,{integer}"),
                         "auto:local-zero-init")
        self.assertEqual(self.verdict("index", {0}, ""), "auto:index-zero")
        self.assertEqual(self.verdict("value", {1}, "ptr,type:pointer"),
                         "auto:pointer-arithmetic")
        self.assertEqual(self.verdict("call", {256}, "sizeof"),
                         "auto:sizeof-arithmetic")
        self.assertEqual(self.verdict("operand(>)", {0}, integer), "auto:sign-test")
        self.assertEqual(self.verdict("value", {0}, f"eq,{integer}",
                                      label="value C::m_itemCount"),
                         "auto:zero-count-compare")
        self.assertEqual(self.verdict("value", {5}, "init,named-def"),
                         "auto:named-definition")
        self.assertEqual(self.verdict("return", {0, 1}, "type:bool",
                                      classification="boolean"),
                         "auto:proven-replacement")
        self.assertEqual(cl.machine_verdict("resource", "", {1, 2}, []),
                         "auto:resource-script")

    def test_small_values_are_not_trivial_by_themselves(self):
        integer = "type:integer"
        pending = [
            ("value", {0}, (f"init,{integer}",), {}),              # a field, not a local
            ("value", {0}, (f"eq,{integer}",), {"label": "value C::m_state"}),
            ("value", {0}, ("eq,type:enum",), {"label": "value C::m_count"}),
            ("value", {0, 2}, (f"init,local,{integer}",) * 2, {}),  # a second value
            ("value", {0}, (f"init,local,{integer}", f"eq,local,{integer}"), {}),
            ("call", {0}, (integer,), {}),
            ("return", {0, 1}, (integer,), {}),
            ("index", {0, 1}, ("",), {}),
            ("value", {4}, ("ptr,type:pointer",), {}),              # a real offset
            ("value", {0}, (f"loop,{integer}", integer), {}),       # one site outside
            ("operand(>)", {1}, (integer,), {}),
            ("operand(&)", {0}, (integer,), {}),
            ("unparsed", {0}, ("",), {}),
        ]
        for kind, values, traits, changes in pending:
            self.assertEqual(self.verdict(kind, values, *traits, **changes),
                             "pending", (kind, values, traits))


class RowTests(unittest.TestCase):
    def test_group_columns_and_candidates(self):
        key = "call:c:@S@W@F@Show#$@E@Mode#:argument:1"
        sites = [site(key, 0, file="src/A/One.cpp", offset=1, dest_type="Mode",
                      traits="type:enum", label="call W::Show(Mode):argument:1"),
                 site(key, 2, file="src/A/One.cpp", offset=2, dest_type="Mode",
                      traits="type:enum", label="call W::Show(Mode):argument:1"),
                 site(key, 2, file="src/A/Two.cpp", offset=3, dest_type="Mode",
                      traits="type:enum", label="call W::Show(Mode):argument:1")]
        rows = cl.build_rows(
            sites, {key: {"MODE_WIDE": 2, "MODE_TALL": 7, "SW_HIDE": 0}},
            {"Mode": {0: ["MODE_NONE"], 2: ["MODE_WIDE"], 7: ["MODE_TALL"]}})
        self.assertEqual(len(rows), 1)
        row = rows[0]
        self.assertEqual(
            (row["kind"], row["type"], row["values"], row["sites"], row["owner"],
             row["files"], row["named_here"], row[ledger.MACHINE]),
            ("call", "Mode", "0,2", 3, "src/A/One.cpp", 2, 3, "pending"))
        self.assertEqual(row["candidates"], "MODE_NONE=0;SW_HIDE=0;MODE_WIDE=2")

    def test_local_destinations_merge_across_offsets(self):
        rows = cl.build_rows(
            [site("value:c:One.cpp@100@F@f#@i", 0, offset=1, traits="loop,type:integer"),
             site("value:c:One.cpp@900@F@f#@i", 0, offset=2, traits="loop,type:integer")],
            {}, {})
        self.assertEqual([(row["key"], row["sites"], row[ledger.MACHINE])
                          for row in rows],
                         [("value:c:One.cpp@F@f#@i", 2, "auto:loop-counter")])

    def test_long_value_sets_are_abbreviated_but_fingerprinted_whole(self):
        def rows(values):
            return cl.build_rows([site(value=value, offset=value) for value in values],
                                 {}, {})
        first, second = rows(range(20)), rows([*range(19), 99])
        self.assertEqual(first[0]["values"], "0,1,2,3,4,5,6,7,8,9,10,11,+8")
        self.assertEqual(first[0]["values"], second[0]["values"])
        committed = ledger.merge(cl.SPEC, [], first).rows
        committed[0][ledger.VERDICT] = "keep"
        merged = ledger.merge(cl.SPEC, committed, second)
        self.assertEqual(merged.reopened, [("value:c:@S@C@FI@m_x", "keep", "values")])

    def test_reopen_on_value_set_or_site_bucket_only(self):
        def rows(values, *, label="value C::m_x"):
            return cl.build_rows([site(value=value, offset=index, label=label)
                                  for index, value in enumerate(values)], {}, {})
        committed = ledger.merge(cl.SPEC, [], rows([0, 0, 3, 3, 3])).rows
        committed[0][ledger.VERDICT] = "enum:Mode"
        same = ledger.merge(cl.SPEC, committed, rows([0, 3, 3, 0, 3, 0],
                                                     label="value C::m_mode"))
        self.assertTrue(same.in_step)                      # 5 and 6 sites: one bucket
        self.assertEqual(same.rows[0]["sites"], "6")
        grown = ledger.merge(cl.SPEC, committed, rows([0, 3] * 5))
        self.assertEqual(grown.reopened[0][2], "sites")
        valued = ledger.merge(cl.SPEC, committed, rows([0, 0, 3, 3, 4]))
        self.assertEqual(valued.reopened[0][2], "values")
        self.assertEqual(valued.rows[0][ledger.VERDICT], "pending")
        self.assertIn("was enum:Mode", valued.rows[0][ledger.NOTE])


class ScanTests(unittest.TestCase):
    SOURCE = (
        "#define LIMIT 16\n"
        "#define WRAP(x) (x)\n"
        "enum Mode { MODE_NONE = 0, MODE_WIDE = 2 };\n"
        "struct W { int m_count; int m_state; Mode m_mode; void Show(Mode m);\n"
        "           void Size(int n); };\n"
        "int Run(W* w, int* p, int n) {\n"
        "  int total = 0;\n"
        "  for (int i = 0; i < 10; i += 1) {\n"
        "    total += p[0];\n"
        "  }\n"
        "  if (w->m_count == 0) { w->m_state = 3; }\n"
        "  if (n > 0) { p = p + 1; }\n"
        "  w->Show(MODE_WIDE);\n"
        "  w->Size(LIMIT);\n"
        "  w->Size(WRAP(7));\n"
        "  return n * sizeof(int) / 4;\n"
        "}\n")

    def scan(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            path = root / "src/Probe.cpp"
            path.parent.mkdir()
            path.write_text(self.SOURCE)
            entry = {"directory": str(root), "file": "src/Probe.cpp",
                     "arguments": ["clang-cl", "/c", "src/Probe.cpp", "/TP"]}
            sites, named, enums, errors = constants.scan_named([entry], repo=root)
            self.assertEqual(errors, [])
            return sites, named, enums

    def test_traits_named_uses_and_macro_arguments(self):
        sites, named, _enums = self.scan()
        lines = self.SOURCE.splitlines()

        def at(text, spelling):
            line = next(i for i, source in enumerate(lines, 1) if text in source)
            found = [s for s in sites if s.line == line and s.spelling == spelling]
            self.assertEqual(len(found), 1, (text, spelling, found))
            return found[0]

        def traits(text, spelling):
            return set(at(text, spelling).traits.split(","))

        self.assertLessEqual({"init", "local", "type:integer"}, traits("int total", "0"))
        self.assertLessEqual({"loop", "local"}, traits("for (int i", "0"))
        self.assertLessEqual({"loop"}, traits("for (int i", "1"))
        self.assertNotIn("loop", traits("for (int i", "10"))
        self.assertLessEqual({"eq", "type:integer"}, traits("m_count == 0", "0"))
        self.assertLessEqual({"init"}, traits("m_state = 3", "3"))
        self.assertIn("ptr", traits("p = p + 1", "1"))
        self.assertIn("sizeof", traits("sizeof(int) / 4", "4"))
        wrapped = at("WRAP(7)", "7")
        self.assertIn("macro-argument", wrapped.traits)
        self.assertEqual(wrapped.context_key, at("WRAP(7)", "7").context_key)
        self.assertTrue(wrapped.context_key.startswith("call:"))
        # the macro body and the enumerator are named uses, not literal sites
        self.assertFalse([s for s in sites if s.spelling == "16"])
        self.assertEqual(named[wrapped.context_key], {"LIMIT": 16})
        show = next(key for key in named if "Show" in key)
        self.assertEqual(named[show], {"MODE_WIDE": 2})

    def test_rows_of_a_scanned_unit(self):
        sites, named, enums = self.scan()
        rows = {row["destination"]: row for row in cl.build_rows(sites, named, enums)}

        def verdict(label):
            return rows[label][ledger.MACHINE]

        self.assertEqual(verdict("value Run::i"), "auto:loop-counter")
        self.assertEqual(verdict("value Run::i via +="), "auto:loop-counter")
        self.assertEqual(verdict("operand(<) Run::i"), "pending")
        self.assertEqual(verdict("value Run::total"), "auto:local-zero-init")
        self.assertEqual(verdict("index Run::p"), "auto:index-zero")
        self.assertEqual(verdict("value W::m_count"), "auto:zero-count-compare")
        self.assertEqual(verdict("value W::m_state"), "pending")
        self.assertEqual(verdict("operand(>) Run::n"), "auto:sign-test")
        self.assertEqual(verdict("value Run::p via +[1]"), "auto:pointer-arithmetic")
        size = next(row for label, row in rows.items() if "W::Size" in label)
        self.assertEqual((size["values"], size["candidates"], size["named_here"]),
                         ("7", "", 1))


if __name__ == "__main__":
    unittest.main()

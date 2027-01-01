"""The globals list's mechanical checks, on synthetic declarations."""

import unittest
from collections import Counter

from gruntz.verify import globals_ledger as gl
from gruntz.verify import ledger
from gruntz.verify.decl_census import Census, Decl

UNITS = {"src/A/One.cpp": "one", "src/A/Two.cpp": "two"}


def var(name, file, offset=10, *, definition=True, usr=None, kind="variable",
        qualified=None, **facts):
    base = {"scope": "file", "storage": "none", "linkage": "external",
            "type": "int", "mangled": f"?{name}@@3HA"}
    if definition:
        base["text"] = f"text-{name}"
    base.update(facts)
    return Decl(usr or f"c:@{name}", kind, name, qualified or name, file, offset,
                1, definition, True,
                tuple(sorted((key, str(value)) for key, value in base.items())))


def retail(data=None, **changes):
    fields = dict(data=data or {}, inside={}, bss={}, link={}, copies=Counter(),
                  bss_names={})
    fields.update(changes)
    return gl.Retail(**fields)


def rows_of(decls, facts=None, uses=None):
    census = Census(decls, uses or {}, {}, [], [])
    return {row["key"]: row for row in gl.build_rows(census, facts or retail(), UNITS)}


class RowTests(unittest.TestCase):
    def test_pinned_global_takes_its_identity_from_retail(self):
        datum = gl.Datum("?g_one@@3HA", "one", "data", 4, "")
        rows = rows_of(
            [var("g_one", "src/A/One.cpp", data="0x1000"),
             var("g_one", "include/A/One.h", definition=False, storage="extern")],
            retail({0x1000: datum}, link={0x1000: "agrees"}),
            {"c:@g_one": {("src/A/One.cpp", 50), ("src/A/Two.cpp", 9)}})
        row = rows["0x00001000"]
        self.assertEqual(
            (row["rva"], row["decorated"], row["linkage"], row["storage"],
             row["size"], row["unit"], row["file"], row["headers"]),
            ("0x00001000", "?g_one@@3HA", "extern", ".data", 4, "one",
             "src/A/One.cpp", "include/A/One.h"))
        self.assertEqual((row["defined"], row["declared"], row["externs"],
                          row["users"], row["order"], row["link"]),
                         (1, 1, "", 2, "ok", "agrees"))
        self.assertEqual(gl.flag_counts([{k: str(v) for k, v in row.items()}]), {})

    def test_two_definitions_of_one_address_are_one_flagged_row(self):
        rows = rows_of([var("g_a", "src/A/One.cpp", data="0x2000"),
                        var("g_b", "src/A/Two.cpp", data="0x2000")])
        row = rows["0x00002000"]
        self.assertEqual((row["defined"], row["name"]), (2, "g_a;g_b"))

    def test_external_global_defined_in_two_units_is_flagged(self):
        rows = rows_of([var("g_dup", "src/A/One.cpp"),
                        var("g_dup", "src/A/Two.cpp")])
        self.assertEqual(rows["One.cpp:g_dup"]["defined"], 2)

    def test_second_header_and_local_externs_are_counted(self):
        rows = rows_of([
            var("g_x", "src/A/One.cpp"),
            var("g_x", "include/A/One.h", definition=False, storage="extern"),
            var("g_x", "include/A/Other.h", definition=False, storage="extern"),
            var("g_x", "src/A/Two.cpp", definition=False, storage="extern"),
            var("g_x", "src/A/Two.cpp", 99, definition=False, storage="extern",
                scope="block-extern")])
        row = rows["One.cpp:g_x"]
        self.assertEqual((row["declared"], row["headers"], row["externs"]),
                         (2, "include/A/One.h;include/A/Other.h", "Two.cpp"))
        counts = gl.flag_counts([{k: str(v) for k, v in row.items()}])
        self.assertEqual(counts["declared in several headers"], 1)
        self.assertEqual(counts["declared by a local extern"], 1)
        self.assertEqual(counts["no retail address"], 1)

    def test_declaration_without_definition_is_a_row(self):
        rows = rows_of([var("g_only", "include/A/One.h", definition=False,
                            storage="extern")])
        row = rows["One.h:g_only"]
        self.assertEqual((row["defined"], row["storage"]), (0, gl.NO_ADDRESS))

    def test_linkage_as_written(self):
        rows = rows_of([
            var("s_file", "src/A/One.cpp", storage="static", linkage="internal"),
            var("s_head", "include/A/One.h", storage="static", linkage="internal"),
            var("s_local", "src/A/One.cpp", 70, scope="function",
                storage="static", linkage="no_linkage", qualified="F()::s_local"),
            var("s_member", "src/A/One.cpp", 90, scope="class",
                qualified="C::s_member")])
        self.assertEqual(
            {row["name"]: row["linkage"] for row in rows.values()},
            {"s_file": "file static", "s_head": "header static",
             "F()::s_local": "function static", "C::s_member": "class static"})

    def test_named_integral_constant_is_not_a_datum_but_a_pinned_one_is(self):
        facts = dict(storage="none", linkage="internal", const=1, init=1)
        rows = rows_of([var("kLimit", "include/A/One.h", **facts),
                        var("kTable", "include/A/One.h", 30, aggregate="constantarray",
                            **facts),
                        var("kPinned", "src/A/One.cpp", data="0x3000", **facts)])
        self.assertEqual(sorted(rows), ["0x00003000", "One.h:kTable"])

    def test_definition_order_against_retail_addresses(self):
        data = {rva: gl.Datum(f"g{rva:x}", "one", "data", 4, "")
                for rva in (0x100, 0x104, 0x108, 0x10c)}
        decls = [var("a", "src/A/One.cpp", 10, data="0x100"),
                 var("b", "src/A/One.cpp", 20, data="0x10c"),
                 var("c", "src/A/One.cpp", 30, data="0x104"),
                 var("d", "src/A/One.cpp", 40, data="0x108")]
        rows = rows_of(decls, retail(data, inside={0x108: "Two.cpp"}))
        self.assertEqual({row["name"]: row["order"] for row in rows.values()},
                         {"a": "ok", "b": "out of order", "c": "ok",
                          "d": "inside Two.cpp"})

    def test_bss_verdict_comes_from_the_name_order_and_is_carried_when_unbuilt(self):
        data = {0x500: gl.Datum("?g_z@@3HA", "one", "bss", 4, "")}
        decl = [var("g_z", "src/A/One.cpp", data="0x500")]
        built = rows_of(decl, retail(data, bss={0x500: "out of place"}))["0x00000500"]
        self.assertEqual((built["bss"], built["order"]), ("out of place", "ok"))
        unbuilt = rows_of(decl, retail(data, bss=None, link=None))["0x00000500"]
        self.assertEqual((unbuilt["bss"], unbuilt["link"]),
                         (ledger.UNMEASURED, ledger.UNMEASURED))

    def test_header_static_reports_its_copies(self):
        copies = Counter({"_s_dir$S": 3})
        names = {"s_dir": Counter({"out of place": 2, "fits": 1})}
        rows = rows_of([var("s_dir", "include/A/One.h", storage="static",
                            linkage="internal", mangled="s_dir")],
                       retail(copies=copies, bss_names=names))
        row = rows["One.h:s_dir"]
        self.assertEqual((row["linkage"], row["copies"], row["bss"]),
                         ("header static", 3, "out of place (2 of 3 units)"))

    def test_template_member_declaration_joins_its_specializations(self):
        rows = rows_of([
            var("s_pool", "include/A/One.h", definition=False, scope="class",
                storage="static", usr="c:@ST>1#T@Pool@s_pool",
                qualified="Pool::s_pool", owner="Pool<T>"),
            var("s_pool", "src/A/One.cpp", scope="class", data="0x700",
                usr="c:@S@Pool>#I@s_pool", qualified="Pool::s_pool",
                owner="Pool<int>")],
            uses={"c:@ST>1#T@Pool@s_pool": {("include/A/One.h", 400)}})
        self.assertEqual(list(rows), ["0x00000700"])
        row = rows["0x00000700"]
        self.assertEqual((row["name"], row["headers"], row["defined"], row["users"]),
                         ("Pool<int>::s_pool", "include/A/One.h", 1, 1))

    def test_message_map_pins_reach_the_macro_generated_statics(self):
        method = Decl("c:@S@CDlg@F@GetMessageMap", "method", "GetMessageMap",
                      "CDlg::GetMessageMap", "src/A/One.cpp", 5, 1, True, False,
                      (("mfc_map", "0x900,0x908"),))
        rows = rows_of([method,
                        var("messageMap", "src/A/One.cpp", 5, scope="class",
                            qualified="CDlg::messageMap"),
                        var("_messageEntries", "src/A/One.cpp", 5, scope="class",
                            qualified="CDlg::_messageEntries")])
        self.assertEqual(sorted(rows), ["0x00000900", "0x00000908"])


class VerdictTests(unittest.TestCase):
    def test_link_verdict(self):
        row = {"status": "paired", "content": "equal", "referents": "agree"}
        self.assertEqual(gl.link_verdict(row), "agrees")
        self.assertEqual(gl.link_verdict({**row, "referents": "differ"}),
                         "referents differ")
        self.assertEqual(gl.link_verdict({**row, "content": "bytes"}),
                         "differs (bytes)")
        self.assertEqual(gl.link_verdict({**row, "status": "retail-only"}),
                         "retail-only")

    def test_bss_verdict(self):
        self.assertEqual(gl.bss_verdict(True, "", ""), "fits")
        self.assertEqual(gl.bss_verdict(False, "", ""), "out of place")
        self.assertEqual(gl.bss_verdict(None, "COMMON: the linker places it", ""),
                         "not judged: COMMON")
        self.assertEqual(
            gl.bss_verdict(None, "", "the only judged global of its unit: nothing"),
            "not judged: the only judged global of its unit")

    def test_reopen_on_a_changed_check_but_not_on_a_directory_move(self):
        def row(**changes):
            base = {"key": "0x1", "rva": "0x1", "name": "g", "decorated": "?g@@3HA",
                    "linkage": "extern", "storage": ".data", "size": 4, "copies": 1,
                    "unit": "one", "file": "src/A/One.cpp", "headers": "", "defined": 1,
                    "declared": 0, "externs": "", "users": 1, "order": "ok", "bss": "",
                    "link": "agrees", ledger.HIDDEN: "t", ledger.MACHINE: "pending"}
            base.update(changes)
            return base
        committed = ledger.merge(gl.SPEC, [], [row()]).rows
        committed[0][ledger.VERDICT] = "ok"
        self.assertTrue(ledger.merge(gl.SPEC, committed, [
            row(file="src/B/One.cpp", users=7)]).in_step)
        for change in ({"order": "out of order"}, {"externs": "Two.cpp"},
                       {"link": "referents differ"}, {ledger.HIDDEN: "u"},
                       {"unit": "two"}, {"file": "src/A/Two.cpp"}):
            merged = ledger.merge(gl.SPEC, committed, [row(**change)])
            self.assertEqual(len(merged.reopened), 1, change)
            self.assertEqual(merged.rows[0][ledger.VERDICT], "pending")
            self.assertIn("was ok", merged.rows[0][ledger.NOTE])


class Spelling(unittest.TestCase):
    def test_a_name_in_an_anonymous_namespace_is_the_same_in_every_checkout(self):
        """clang puts a hash of the source's path into the name."""
        class Fact:
            def __init__(self, number):
                self.facts = {"mangled": f"?s_seed@?1??Roll@?A0x{number}@@YAHXZ@4JA",
                              "linkage": "internal"}

            def fact(self, name):
                return self.facts.get(name, "")
        names = {gl._decorated(Fact(number)) for number in ("695AA176", "B141E636")}
        self.assertEqual(len(names), 1)
        self.assertIn("?A0x@@", names.pop())


if __name__ == "__main__":
    unittest.main()

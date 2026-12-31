"""Provenance and consistency flags of the names list, on synthetic input."""

import unittest

from gruntz.verify import ledger
from gruntz.verify import names_ledger as nl
from gruntz.verify.decl_census import Census, Decl


def oracles(**changes):
    fields = dict(rtti={}, rtti_templates=set(), tokens={}, qualified={}, files={},
                  strings=set(), verbatim={}, lineage={}, library={}, editor=set(),
                  asset_keys={}, rtti_sources=set())
    fields.update(changes)
    return nl.Oracles(**fields)


def item(kind, qualified, owner="include/A/One.h", **facts):
    return nl.Item(kind, qualified.rsplit("::", 1)[-1], qualified, owner, facts)


def decl(kind, qualified, file="include/A/One.h", offset=1, *, definition=True,
         usr=None, spelled=True, **facts):
    return Decl(usr or f"usr:{kind}:{qualified}", kind, qualified.rsplit("::", 1)[-1],
                qualified, file, offset, 1, definition, spelled,
                tuple(sorted((key, str(value)) for key, value in facts.items())))


class ImageTests(unittest.TestCase):
    def test_rtti_descriptors(self):
        image = (b"\0.?AVCGrunt@@\0junk.?AUPoint@@\0.?AVInner@Outer@@\0"
                 b".?AV?$zSymTab@H@@\0.?AW4Kind@@\0.?AVnot terminated")
        names, templates = nl.rtti_names(image)
        self.assertEqual(names, {"CGrunt": "class", "Point": "struct",
                                 "Outer::Inner": "class", "Kind": "enum"})
        self.assertEqual(templates, {"zSymTab"})

    def test_string_index(self):
        image = (b"\0CDirectDrawMgr::GetGDISurface() - Cannot get the GDI surface!\0"
                 b"C:\\Proj\\DDrawMgr\\ddrawmgr.h\0GetTickCount\0Grunt\0ab\0"
                 b".?AVCGrunt@@\0")
        tokens, qualified, files, whole = nl.string_index(image, {"GetTickCount"})
        self.assertIn("CDirectDrawMgr::GetGDISurface", qualified)
        self.assertEqual(files, {"ddrawmgr.h": "ddrawmgr.h"})
        self.assertEqual(whole, {"Grunt"})
        self.assertIn("surface", tokens)
        self.assertNotIn("GetTickCount", tokens)      # an import, not a quotation
        self.assertNotIn("AVCGrunt", tokens)          # a descriptor, not a string

    def test_lineage_names_need_an_outside_take_and_both_spellings(self):
        rows = [
            {"id": "r1", "decision": "take", "source_path": "libs/RegMgr/regmgr.h",
             "source_symbol": "CRegMgr::IsValid", "gruntz_symbol": "CRegMgr::IsValid"},
            {"id": "r2", "decision": "take-adapted", "source_path": "sdk/inc/v.h",
             "source_symbol": "LTVector2::Init", "gruntz_symbol": "DoubleVector2::Init"},
            {"id": "r3", "decision": "do-not-take", "source_path": "libs/x.h",
             "source_symbol": "CGone::Method", "gruntz_symbol": "CGone::Method"},
            {"id": "r4", "decision": "take", "source_path": "include/Gruntz/Own.h",
             "source_symbol": "COwn::Helper", "gruntz_symbol": "COwn::Helper"},
            {"id": "r5", "decision": "take", "source_path": "libs/lith/basehash.h",
             "source_symbol": "CBaseHash and CBaseHashItem", "gruntz_symbol": "same"},
        ]
        names = nl.lineage_names(rows)
        self.assertEqual(names["CRegMgr::IsValid"], "r1")
        self.assertEqual(names["CRegMgr"], "r1")
        self.assertEqual(names["CBaseHashItem"], "r5")
        for absent in ("IsValid", "DoubleVector2::Init", "LTVector2::Init",
                       "CGone::Method", "COwn::Helper", "and"):
            self.assertNotIn(absent, names)

    def test_editor_names_come_from_table_rows_only(self):
        text = ("Prose mentions `NotALabel`.\n"
                "| No Hit | `0x1` | GZ CW GM | `WWD_GAME_OBJECT_FLAG_NO_HIT` |\n")
        self.assertEqual(nl.editor_names(text), {"WWD_GAME_OBJECT_FLAG_NO_HIT"})


class ProvenanceTests(unittest.TestCase):
    def test_each_oracle(self):
        o = oracles(
            rtti={"CGrunt": "class"}, rtti_templates={"zSymTab"},
            qualified={"CMgr::Open": "CMgr::Open failed"},
            tokens={"m_pSurface": "m_pSurface != NULL", "Create": "Create failed"},
            files={"ddrawmgr.h": "ddrawmgr.h"},
            verbatim={"include/Lith/baselist.h": "avp2-lith-baselist-h"},
            lineage={"CRegMgr::IsValid": "row-1"},
            library={"_MyAlloc": "LIBCMT"}, editor={"SPRITE_STATE_MIRROR"},
            asset_keys={"gruntpuddle": "GruntPuddle"})
        cases = [
            (item("class", "CGrunt"), "rtti"),
            (item("class", "zSymTab", template="1"), "rtti"),
            (item("method", "CMgr::Open"), "string"),
            (item("field", "CSurf::m_pSurface"), "string"),
            (item("method", "CThing::Create"), "ours"),       # a common word
            (item("file", "DDrawMgr.h", "include/DDrawMgr/DDrawMgr.h"), "string"),
            (item("file", "baselist.h", "include/Lith/baselist.h"), "lineage"),
            (item("method", "CBaseList::Insert", "include/Lith/baselist.h"), "lineage"),
            (item("method", "CRegMgr::IsValid"), "lineage"),
            (item("method", "CDlg::OnInitDialog", sdk="1"), "sdk"),
            (item("function", "MyAlloc", mangled="_MyAlloc"), "library"),
            (item("enumerator", "SpriteState::SPRITE_STATE_MIRROR"), "editor"),
            (item("class", "CGruntPuddle"), "asset-key"),
            (item("field", "CThing::m_gruntPuddle"), "ours"),
            (item("class", "CNowhere"), "ours"),
        ]
        for subject, wanted in cases:
            self.assertEqual(nl.classify(subject, o)[0], wanted, subject.qualified)

    def test_word_evidence_is_marked_as_a_lead(self):
        o = oracles(tokens={"m_pSurface": "m_pSurface != NULL"},
                    qualified={"CMgr::Open": "CMgr::Open failed"})
        self.assertTrue(nl.classify(item("field", "C::m_pSurface"), o)[1]
                        .startswith(nl.WORD))
        self.assertFalse(nl.classify(item("method", "CMgr::Open"), o)[1]
                         .startswith(nl.WORD))


class FlagTests(unittest.TestCase):
    def test_accessor_names(self):
        for method, field in (("GetWidth", "m_width"), ("GetWidth", "m_nWidth"),
                              ("IsDead", "m_bDead"), ("IsDead", "m_isDead"),
                              ("SetOwner", "m_pOwner"), ("HasUsedCheats", "m_cheatsUsed"),
                              ("GetX", "m_x"), ("Update", "m_count")):
            self.assertFalse(nl.accessor_mismatch(method, field), (method, field))
        for method, field in (("GetFoo", "m_bar"), ("GetFrameCount", "m_maxRadius"),
                              ("SetEnabled", "m_midiAvailable"), ("GetX", "m_pos")):
            self.assertTrue(nl.accessor_mismatch(method, field), (method, field))

    def test_text_key_names(self):
        for name, text in (("kGruntKey", "Grunt"), ("LOGIC_NAME_GRUNT", "Grunt"),
                           ("g_szPuddle", "GruntPuddle"), ("kTitle", "Hello, world"),
                           ("kFormat", "%d of %d")):
            self.assertFalse(nl.text_key_mismatch(name, text), (name, text))
        for name, text in (("kGruntKey", "Warlord"), ("g_puddleSpriteKey", "Splash")):
            self.assertTrue(nl.text_key_mismatch(name, text), (name, text))

    def test_spelling_flags(self):
        cases = {
            "m_pad10": ["address-name"], "m_reserved170": ["address-name"],
            "sub_401000": ["address-name"], "g_ratingRaw_64da84": ["address-name"],
            "m_10map": ["address-name"], "Func_0x1234": ["address-name"],
            "m_unknown1c": ["placeholder", "address-name"],
            "m_unknown3": ["placeholder"], "Unk2": ["placeholder"],
            "m_field1C": ["placeholder", "address-name"],
            "m_byte1": ["ordinal-name"], "Helper2": ["ordinal-name"],
            "Step_3": ["ordinal-name"],
            "MOVING_DEATH_A_SW_1": [], "Blit16": [], "m_x1": [], "Convert24To16": [],
            "m_playField": [], "CTextField": [], "m_width": [], "GetCount": [],
        }
        for name, wanted in cases.items():
            self.assertEqual(nl.spelling_flags(name), wanted, name)

    def test_rtti_flags(self):
        o = oracles(rtti={"CNamed": "class", "Plain": "class"})
        polymorphic = dict(key="class", polymorphic="1", rtti_expected="1")
        self.assertEqual(nl.consistency_flags(
            item("class", "CMissing", **polymorphic), "ours", o), ["no-rtti"])
        self.assertEqual(nl.consistency_flags(
            item("class", "CNamed", **polymorphic), "rtti", o), [])
        self.assertEqual(nl.consistency_flags(
            item("class", "CMissing", key="class", polymorphic="1"), "ours", o), [])
        self.assertEqual(nl.consistency_flags(
            item("struct", "Plain", key="struct"), "rtti", o), ["rtti-key:class"])

    def test_flags_are_for_unproven_names_only(self):
        o = oracles()
        accessor = item("method", "C::GetFoo", returns="m_bar")
        self.assertEqual(nl.consistency_flags(accessor, "ours", o), ["accessor:m_bar"])
        self.assertEqual(nl.consistency_flags(accessor, "string", o), [])


class RowTests(unittest.TestCase):
    def rows(self, decls, uses=None, files=(), **facts):
        census = Census(decls, uses or {}, {"include/A/One.h": {"src/A/One.cpp"}}, [], [])
        return {row["key"]: row for row in nl.build_rows(census, oracles(**facts),
                                                         list(files))}

    def test_overloads_share_a_row_and_a_local_name_carries_its_file(self):
        rows = self.rows([
            decl("method", "C::Load", usr="u1", definition=False),
            decl("method", "C::Load", offset=30, usr="u2", definition=False),
            decl("method", "C::Load", "src/A/One.cpp", usr="u1"),
            decl("function", "Helper", "src/A/One.cpp", static="1"),
            decl("variable", "s_count", "src/A/One.cpp", offset=9, scope="file"),
            decl("variable", "s_local", "src/A/One.cpp", offset=20, scope="function"),
            decl("variable", "messageMap", "src/A/One.cpp", offset=40, spelled=False,
                 scope="class"),
        ], uses={"u1": {("src/A/One.cpp", 100), ("include/A/One.h", 1)},
                 "u2": {("src/A/One.cpp", 200)}})
        self.assertEqual(sorted(rows), ["function:Helper@One.cpp",
                                        "global:s_count@One.cpp", "method:C::Load"])
        row = rows["method:C::Load"]
        self.assertEqual((row["owner"], row["uses"], row["provenance"]),
                         ("include/A/One.h", 2, "ours"))

    def test_files_are_rows(self):
        rows = self.rows([], files=["include/A/One.h", "src/A/One.cpp",
                                    "src/B/One.cpp"])
        self.assertEqual(sorted(rows), ["file:A/One.cpp", "file:B/One.cpp",
                                        "file:One.h"])
        self.assertEqual(rows["file:One.h"]["uses"], 1)

    def test_machine_verdict_is_auto_only_for_strong_unflagged_evidence(self):
        rows = self.rows(
            [decl("class", "CGrunt", key="class"),
             decl("struct", "Plain", key="struct"),
             decl("field", "C::m_pSurface"),
             decl("method", "C::GetFoo", returns="m_bar"),
             decl("class", "CGruntPuddle", offset=50, key="class")],
            rtti={"CGrunt": "class", "Plain": "class"},
            tokens={"m_pSurface": "m_pSurface != NULL"},
            asset_keys={"gruntpuddle": "GruntPuddle"})
        self.assertEqual(
            {key: row[ledger.MACHINE] for key, row in rows.items()},
            {"class:CGrunt": "auto:rtti", "struct:Plain": "pending",
             "field:C::m_pSurface": "pending", "method:C::GetFoo": "pending",
             "class:CGruntPuddle": "pending"})
        self.assertEqual(rows["struct:Plain"]["flags"], "rtti-key:class")

    def test_the_jump_table_column(self):
        thunks = {"?Pick@CGrunt@@QAEHXZ": "fits", "?Pick@CGrunt@@QAEHH@Z": "out",
                  "?Lib@CGrunt@@QAEXXZ": "not judged: library object",
                  "??1CGrunt@@QAE@XZ": "fits", "??0CGrunt@@QAE@XZ": "out",
                  "??0CWrong@@QAE@XZ": "out"}
        def column(kind, qualified, **facts):
            return nl.thunk_column(item(kind, qualified, **facts), thunks)
        self.assertEqual(column("method", "CGrunt::Pick",
                                mangled="?Pick@CGrunt@@QAEHXZ"), "fits")
        self.assertEqual(column("method", "CGrunt::Pick", mangled=
                                "?Pick@CGrunt@@QAEHH@Z;?Pick@CGrunt@@QAEHXZ"),
                         "out (1 of 2)")
        self.assertEqual(column("method", "CGrunt::Lib",
                                mangled="?Lib@CGrunt@@QAEXXZ"),
                         "not judged: library object")
        self.assertEqual(column("function", "Free", mangled="?Free@@YAXXZ"),
                         "not judged: no retail address")
        self.assertEqual(column("class", "CGrunt"), "fits")
        self.assertEqual(column("class", "CWrong"), "out")
        self.assertTrue(column("struct", "Plain").startswith("not judged: "))
        self.assertEqual(column("field", "CGrunt::m_x"), "")
        self.assertEqual(nl.thunk_column(item("class", "CGrunt"), None),
                         ledger.UNMEASURED)

    def test_the_jump_table_column_reopens_nothing(self):
        row = {"key": "method:C::F", "kind": "method", "name": "C::F",
               "owner": "include/A/One.h", "uses": 1, "provenance": "ours",
               "evidence": "", "flags": "", "thunk": "fits",
               ledger.MACHINE: ledger.PENDING}
        rows = ledger.merge(nl.SPEC, [], [row]).rows
        rows[0][ledger.VERDICT] = "keep"
        merged = ledger.merge(nl.SPEC, rows, [{**row, "thunk": "out"}])
        self.assertTrue(merged.in_step)
        self.assertEqual((merged.rows[0]["thunk"], merged.rows[0][ledger.VERDICT]),
                         ("out", "keep"))
        # without a build the committed value stands
        kept = ledger.merge(nl.SPEC, rows, [{**row, "thunk": ledger.UNMEASURED}])
        self.assertEqual(kept.rows[0]["thunk"], "fits")

    def test_provenance_or_flag_change_reopens_a_reviewed_name(self):
        def current(**changes):
            base = {"key": "class:CThing", "kind": "class", "name": "CThing",
                    "owner": "include/A/Thing.h", "uses": 4, "provenance": "ours",
                    "evidence": "", "flags": "", ledger.MACHINE: "pending"}
            base.update(changes)
            return base
        committed = ledger.merge(nl.SPEC, [], [current()]).rows
        committed[0][ledger.VERDICT] = "keep"
        self.assertTrue(ledger.merge(nl.SPEC, committed, [
            current(uses=9, owner="include/B/Thing.h", evidence="x")]).in_step)
        for change in ({"provenance": "rtti"}, {"flags": "no-rtti"},
                       {"owner": "include/A/Other.h"}, {"kind": "struct"}):
            self.assertEqual(len(ledger.merge(
                nl.SPEC, committed, [current(**change)]).reopened), 1, change)

    def test_rename_verdict_leaves_a_note_on_the_new_row(self):
        old = {"key": "class:COld", "kind": "class", "name": "COld",
               ledger.VERDICT: "rename:CNew", ledger.NOTE: "RTTI says CNew"}
        new = {"key": "class:CNew", "kind": "class", "name": "CNew",
               "owner": "include/A/New.h", "uses": 1, "provenance": "rtti",
               "evidence": "", "flags": "", ledger.MACHINE: "auto:rtti"}
        merged = ledger.merge(nl.SPEC, [old], [new])
        self.assertEqual(nl.carry_renames(merged), 1)
        self.assertEqual(merged.rows[0][ledger.NOTE],
                         "renamed from COld. RTTI says CNew")


if __name__ == "__main__":
    unittest.main()

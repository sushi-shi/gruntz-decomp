"""What counts as an edit of a function, and where its text is."""

import unittest

from gruntz.verify import fingerprint_text as text
from gruntz.verify.fingerprints import (EDITED, FALLBACK, SAME, UNKNOWN,
                                        Fingerprint, compare, real_edit)

BODY = """i32 CGrunt::Step(ActionMode mode, i32 dx) {
    if (mode == ACTION_WALK && m_ready) {
        Move(dx + 4, "walk");   // one tile
        return m_owner->Place(this);
    }
    return 0;
}
"""


class TheText(unittest.TestCase):
    def same(self, other):
        self.assertEqual(text.of_text(BODY), text.of_text(other))

    def differs(self, *pair):
        self.assertIn(pair[0], BODY)
        self.assertNotEqual(text.of_text(BODY), text.of_text(BODY.replace(*pair)), pair)

    def test_layout_and_comments_do_not_count(self):
        self.same(BODY.replace("\n", " ").replace("// one tile", ""))
        self.same(BODY.replace("(ActionMode mode, i32 dx)",
                               "(\n    ActionMode mode,\n    i32 dx\n)")
                  .replace("    ", "\t").replace("dx + 4", "dx+4"))

    def test_a_rename_of_anything_does_not_count(self):
        for old, new in (("CGrunt", "CUnit"), ("Step", "Idle"), ("mode", "action"),
                         ("ActionMode", "GruntAction"), ("ACTION_WALK", "WALK"),
                         ("m_owner", "m_pOwner"), ("Place", "SetUnit")):
            self.same(BODY.replace(old, new))

    def test_structure_literals_and_keyword_types_count(self):
        for pair in (("dx + 4", "dx - 4"), ("dx + 4", "4 + dx"), ("+ 4", "+ 5"),
                     ('"walk"', '"run"'), ("&& m_ready", ""), ("==", "!="),
                     ("return 0;", ""), ("ActionMode mode", "int mode"),
                     ("i32 CGrunt", "virtual i32 CGrunt"), ("->", "."),
                     ("    return 0;", "    Move(dx);\n    return 0;")):
            self.differs(*pair)

    def test_names_keep_their_places(self):
        self.assertNotEqual(text.of_text("int f(int a, int b) { return a - b; }"),
                            text.of_text("int f(int a, int b) { return b - a; }"))
        # two names made one, as when two functions become overloads
        self.assertNotEqual(text.of_text("void f() { Walk(); Run(); }"),
                            text.of_text("void f() { Walk(); Walk(); }"))

    def test_one_name_for_another_throughout_reads_as_a_rename(self):
        self.assertEqual(text.of_text("int f() { return m_a; }"),
                         text.of_text("int f() { return m_b; }"))

    def test_directives_and_assembly(self):
        self.assertNotEqual(text.of_text("#ifdef A\nf();\n#endif\n"),
                            text.of_text("#ifndef A\nf();\n#endif\n"))
        asm = "void f(int count) { __asm { mov eax, count\n add eax, ebx } }"
        self.assertEqual(text.of_text(asm), text.of_text(asm.replace("count", "total")))
        self.assertNotEqual(text.of_text(asm), text.of_text(asm.replace("ebx", "ecx")))


class WhereItIs(unittest.TestCase):
    def read(self, source):
        return text.read(source)[1]

    def test_a_label_finds_overloads_constructors_and_inline_functions(self):
        found = self.read("""
            RVA(0x1000, 0x10)
            // what it does
            void CFoo::Set(int a) { m_a = a; }
            RVA(0x1010, 0x10)
            void CFoo::Set(char* a) { if (a) { m_b = a; } }
            RVA(0x1020, 0x10)
            CFoo::CFoo() : m_a(0), m_b(NULL) { Reset(); }
            struct CBar { RVA(0x1030, 0x5) int Get() const { return m_x; } int m_x; };
        """)
        self.assertEqual(found, {
            0x1000: text.of_text("void CFoo::Set(int a) { m_a = a; }"),
            0x1010: text.of_text("void CFoo::Set(char* a) { if (a) { m_b = a; } }"),
            0x1020: text.of_text("CFoo::CFoo() : m_a(0), m_b(NULL) { Reset(); }"),
            0x1030: text.of_text("int Get() const { return m_x; }")})

    def test_labels_without_a_body_and_labels_in_between(self):
        self.assertEqual(self.read("RVA(0x1000, 0x10)\nvoid f();\nvoid g() {}"), {})
        self.assertEqual(self.read("RVA_COMPGEN(0x1000, 0x1e, ??_GCFoo@@UAEPAXI@Z)\n"
                                   "void g() {}"), {})
        self.assertEqual(self.read("#define RVA(addr, size)\nvoid g() {}"), {})
        self.assertEqual(self.read("RVA(0x1000, 0x5)\nDATA(0x2000)\nvoid g() {}"),
                         {0x1000: text.of_text("void g() {}")})

    def test_a_message_map_is_the_text_of_its_function(self):
        found = self.read("RVA(0x1000, 0x6)\nDATA_MESSAGE_MAP(0x1, 0x2)\n"
                          "BEGIN_MESSAGE_MAP(CDlg, CDialog)\n  ON_WM_PAINT()\n"
                          "END_MESSAGE_MAP()\nRVA(0x1010, 0x5)\nvoid g() {}\n")
        self.assertEqual(sorted(found), [0x1000, 0x1010])
        self.assertEqual(found[0x1010], text.of_text("void g() {}"))


class Comparison(unittest.TestCase):
    NOW = Fingerprint("n1:aaa", ("written", FALLBACK + "file"))

    def test_each_rule_compares_with_its_own(self):
        self.assertEqual(compare("n1:aaa", self.NOW), SAME)
        self.assertEqual(compare("n1:bbb", self.NOW), EDITED)
        self.assertEqual(compare("written", self.NOW), SAME)
        self.assertEqual(compare("rewritten", self.NOW), EDITED)

    def test_what_cannot_be_compared_is_no_edit(self):
        # the old rule did not find this function's text
        self.assertEqual(compare("written", Fingerprint("n1:aaa", (FALLBACK + "x",))), UNKNOWN)
        self.assertEqual(compare(FALLBACK + "older", self.NOW), UNKNOWN)
        self.assertEqual(compare(FALLBACK + "file", self.NOW), SAME)
        self.assertEqual(compare("n1:aaa", FALLBACK + "x"), UNKNOWN)
        self.assertFalse(real_edit(FALLBACK + "older", self.NOW))


if __name__ == "__main__":
    unittest.main()
